// Прогон общего тестового контракта репозитория над SQLite-адаптером и
// собственные для проверки SQLite-слоя тесты: устойчивость к перезапуску,
// все шесть статусов, точность времени, встроенный NUL, удаление, а также
// корректное поведение при поврежденных данных и неверных входных условиях.
//
// Базы хранятся во временных каталогах и гарантированно удаляются (RAII),
// даже при сбое — поэтому имена не статические и не сталкиваются между runs.

#include "repo/sqlite_task_repository.hpp"
#include "core/task.hpp"
#include "repository_contract.hpp"

#include <sqlite3.h>

#include <chrono>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

// Уникальный временной каталог с базой внутри; удаляет себя при выходе.
// Каталог создаётся атомарно через mkdtemp(), поэтому два теста в одном
// процессе не могут столкнуться одним и тем же каталогом.
class TempDb {
public:
    explicit TempDb(std::string tag)
    {
        const std::string template_path = fs::temp_directory_path().string() +
            "/adr_sqlite_test_" + std::to_string(::getpid()) + "_" + tag +
            "_XXXXXX";
        std::vector<char> buffer(template_path.begin(), template_path.end());
        buffer.push_back('\0');
        char* created = mkdtemp(buffer.data());
        if (created == nullptr) {
            throw std::runtime_error(
                "failed to create unique temp directory for tag '" + tag +
                "': " + std::strerror(errno));
        }
        dir_ = fs::path(created);
        db_ = dir_ / "test.db";
    }

    ~TempDb()
    {
        std::error_code ec;
        fs::remove_all(dir_, ec);
    }

    TempDb(const TempDb&) = delete;
    TempDb& operator=(const TempDb&) = delete;

    const fs::path& dir() const { return dir_; }
    const fs::path& db() const { return db_; }

private:
    fs::path dir_;
    fs::path db_;
};

int t_failures = 0;

void check(const char* name, bool ok)
{
    std::printf("%s%s\n", ok ? "PASS: " : "FAIL: ", name);
    if (!ok) {
        ++t_failures;
    }
}

// Открывает БД напрямую и применяет SQL — только для подготовки
// поврежденного состояния, которое репозиторий сам создать не позволяет.
void runRawSql(const fs::path& db, const char* sql)
{
    sqlite3* raw = nullptr;
    const int open_rc =
        sqlite3_open_v2(db.c_str(), &raw, SQLITE_OPEN_READWRITE, nullptr);
    // SQLite может выделить sqlite3* даже при ошибке открытия, поэтому
    // указатель сразу передаётся под RAII — до проверки результата.
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> guard{
        raw, &sqlite3_close};
    if (open_rc != SQLITE_OK) {
        // sqlite3_errmsg(nullptr) не определён — raw может быть нулевым при
        // ошибке выделения памяти, поэтому проверяем указатель до вызова.
        const char* msg = (raw != nullptr) ? sqlite3_errmsg(raw) : nullptr;
        throw std::runtime_error(
            "failed to open database for test setup: " + db.string() +
            " -> " + (msg != nullptr ? msg : "unknown error"));
    }
    if (sqlite3_exec(raw, sql, nullptr, nullptr, nullptr) != SQLITE_OK) {
        const char* msg = sqlite3_errmsg(raw);
        throw std::runtime_error(std::string("test setup SQL failed: ") + sql +
            " -> " + (msg != nullptr ? msg : "unknown error"));
    }
}

// Гарантированно восстанавливает права каталога при выходе из области
// видимости, даже если между запретом записи и очисткой возникнет исключение.
// Это поддерживает гарантию TempDb удалять содержимое каталога и при сбое.
class DirModeRestore {
public:
    explicit DirModeRestore(fs::path path, mode_t mode)
        : path_(std::move(path)), mode_(mode) {}

    ~DirModeRestore()
    {
        // Игнорируем результат: цель — вернуть каталог в рабочее состояние
        // для последующей очистки, а не сообщить об ошибке.
        ::chmod(path_.c_str(), mode_);
    }

    DirModeRestore(const DirModeRestore&) = delete;
    DirModeRestore& operator=(const DirModeRestore&) = delete;

private:
    fs::path path_;
    mode_t mode_;
};

template <class TimeT>
void saveTask(const fs::path& db, const std::string& id,
              const std::string& desc, TimeT created, TimeT modified)
{
    adr::repo::SQLiteTaskRepository repo(db);
    repo.save(adr::core::Task(id, desc, created, modified));
}

} // namespace

int main()
{
    using namespace adr::repo::testing;
    using adr::core::Task;
    using adr::core::TaskStatus;

    // 1. Общий контракт над SQLite.
    {
        TempDb tdb("contract");
        adr::repo::SQLiteTaskRepository repo(tdb.db());
        const int failures = run_repository_contract(repo);
        check("shared repository contract passes on SQLite", failures == 0);
    }

    // 2. Устойчивость к перезапуску: задача переживает уничтожение репозитория
    //    и восстановление из той же базы, с точными временными метками.
    {
        TempDb tdb("persist");
        const auto created = at_us(1'000'000);
        const auto modified = at_us(2'500'750);
        saveTask(tdb.db(), "persist", "survive", created, modified);

        adr::repo::SQLiteTaskRepository repo2(tdb.db());
        auto got = repo2.get("persist");
        check("task persists after repo destruction + reopen",
              got.has_value() && got->description() == "survive");
        if (got) {
            check("exact timestamps survive reopen",
                  got->createdAt() == created && got->modifiedAt() == modified);
        }
    }

    // 3. Все шесть статусов переживают перезапуск.
    {
        TempDb tdb("statuses");
        const TaskStatus statuses[] = {
            TaskStatus::Pending, TaskStatus::InProgress, TaskStatus::Blocked,
            TaskStatus::Completed, TaskStatus::Failed, TaskStatus::Cancelled,
        };
        {
            adr::repo::SQLiteTaskRepository repo(tdb.db());
            std::int64_t i = 0;
            for (TaskStatus s : statuses) {
                repo.save(reach_status("ST-" + std::to_string(i++), s));
            }
        }
        adr::repo::SQLiteTaskRepository repo2(tdb.db());
        std::int64_t i = 0;
        bool all_ok = true;
        for (TaskStatus s : statuses) {
            auto got = repo2.get("ST-" + std::to_string(i++));
            if (!(got && got->status() == s)) {
                all_ok = false;
            }
        }
        check("all six statuses survive reopen", all_ok);
    }

    // 4. Встроенный NUL, перевод строки, табуляция, кавычка и обратный
    //    слэш в ID и описании сохраняются без потерь.
    {
        TempDb tdb("nul");
        adr::repo::SQLiteTaskRepository repo(tdb.db());
        const std::string id{"a\0b", 3};  // 'a', NUL, 'b'
        const std::string desc = std::string{
            'l', 'i', 'n', 'e', '1', '\n',
            'l', 'i', 'n', 'e', '2', '\t',
            '"', 'q', '"', '\\',
            '\0',
            'e', 'n', 'd',
        };
        repo.save(Task(id, desc, at_us(1'000'000), at_us(2'000'000)));
        auto got = repo.get(id);
        check("embedded NUL/newline/quote round-trips in id and description",
              got.has_value() && got->id() == id &&
              got->description() == desc);
    }

    // 5. Удаление переживает перезапуск: удаленная запись остается отсутствующей,
    //    соседняя — на месте.
    {
        TempDb tdb("remopen");
        saveTask(tdb.db(), "gone", "remove me", at_us(1'000'000),
                 at_us(1'000'000));
        saveTask(tdb.db(), "stay", "stay", at_us(1'000'000), at_us(1'000'000));
        {
            adr::repo::SQLiteTaskRepository repo(tdb.db());
            check("remove before close returns true",
                  repo.remove("gone") == true);
        }
        adr::repo::SQLiteTaskRepository repo2(tdb.db());
        check("removed record stays absent after reopen",
              repo2.get("gone").has_value() == false);
        check("other record survives reopen",
              repo2.get("stay").has_value() == true);
    }

    // 6. Некорректный статус в БД -> StorageError, а не тихое сведение к Pending.
    {
        TempDb tdb("corrupt");
        saveTask(tdb.db(), "corrupt", "bad status", at_us(1'000'000),
                 at_us(1'000'000));
        runRawSql(tdb.db(), "UPDATE tasks SET status = 99 WHERE id = 'corrupt'");

        bool got_error = false;
        {
            adr::repo::SQLiteTaskRepository repo(tdb.db());
            try {
                auto v = repo.get("corrupt");
                (void)v;
            } catch (const adr::repo::StorageError&) {
                got_error = true;
            }
        }
        check("invalid stored status produces StorageError", got_error);
    }

    // 7. Версия схемы новее поддерживаемой -> StorageError при открытии.
    {
        TempDb tdb("futurever");
        saveTask(tdb.db(), "x", "x", at_us(1'000'000), at_us(1'000'000));
        runRawSql(tdb.db(), "PRAGMA user_version = 2;");

        bool threw = false;
        try {
            adr::repo::SQLiteTaskRepository repo(tdb.db());
        } catch (const adr::repo::StorageError&) {
            threw = true;
        }
        check("future schema version produces StorageError", threw);
    }

    // 8. Недействительный путь к БД (родительский каталог отсутствует) ->
    //    StorageError в конструкторе.
    {
        const fs::path base =
            fs::temp_directory_path() /
            ("adr_badpath_" + std::to_string(::getpid()));
        const fs::path db = base / "no_such_dir" / "test.db";
        bool threw = false;
        try {
            adr::repo::SQLiteTaskRepository repo(db);
        } catch (const adr::repo::StorageError&) {
            threw = true;
        }
        check("unusable database path produces StorageError", threw);
        std::error_code ec;
        fs::remove_all(base, ec);
    }

    // 9. Ошибка записи -> StorageError. Недоступный для записи каталог не
    //    позволяет SQLite создать rollback-журнал на этапе выполнения. Если
    //    ограничение не применимо (например, запуск от root), проверка
    //    пропускается, а не падает.
    {
        TempDb tdb("writefail");
        saveTask(tdb.db(), "x", "x", at_us(5'000'000), at_us(5'000'000));

        // Сохраняем исходные права каталога (mkdtemp даёт 0700), затем запрещаем
        // запись. Guard создаётся сразу после chmod(), чтобы исключение между
        // запретом записи и проверкой не оставило каталог недоступным для очистки.
        // stat() и chmod() проверяются: если исходные права не определились или
        // запрет записи не установился, это ошибка подготовки теста, а не тихое
        // продолжение с предположением 0700.
        struct stat st{};
        if (::stat(tdb.dir().c_str(), &st) != 0) {
            throw std::runtime_error(
                std::string("failed to stat temp directory for write-failure test: ") +
                std::strerror(errno));
        }
        const mode_t original_mode = st.st_mode;
        if (::chmod(tdb.dir().c_str(), 0555) != 0) {
            throw std::runtime_error(
                std::string("failed to restrict temp directory in write-failure test: ") +
                std::strerror(errno));
        }
        DirModeRestore restore(tdb.dir(), original_mode);

        bool restricted = true;
        {
            std::ofstream probe(tdb.dir() / "probe.tmp", std::ios::binary);
            if (probe) {
                restricted = false;
            }
        }

        if (!restricted) {
            // Ограничение не сработало (например, запуск от root): проверка
            // пропускается, а не падает.
            std::printf(
                "SKIP: SQLite write-failure (directory not actually restricted)\n");
        } else {
            // Каталог всё ещё недоступен для записи — журнал транзакции не
            // создаётся, поэтому запись завершается ошибкой, которую репозиторий
            // сводит к StorageError.
            bool got_error = false;
            {
                adr::repo::SQLiteTaskRepository repo(tdb.db());
                try {
                    repo.save(Task("y", "y", at_us(6'000'000),
                                   at_us(6'000'000)));
                } catch (const adr::repo::StorageError&) {
                    got_error = true;
                }
            }
            check("SQLite write failure translates to StorageError", got_error);
        }
    }

    // 11. Timestamp boundaries: TimePoint::min()/max() are about 292 million
    //    years from the epoch on this microsecond-resolution platform, i.e. far
    //    outside the common representable range R. The SQLite adapter rejects
    //    them with StorageError (they cannot be stored as int64 nanoseconds).
    //    This exercises the R boundary from the outside; the InMemory suite
    //    covers the same values from the accepting side.
    {
        TempDb tdb("tpbound");
        adr::repo::SQLiteTaskRepository repo(tdb.db());
        const auto tmin = Task::TimePoint::min();
        const auto tmax = Task::TimePoint::max();
        bool minThrew = false, maxThrew = false;
        try {
            repo.save(Task("TP-MIN", "min boundary", tmin, tmin));
        } catch (const adr::repo::StorageError&) { minThrew = true; }
        try {
            repo.save(Task("TP-MAX", "max boundary", tmax, tmax));
        } catch (const adr::repo::StorageError&) { maxThrew = true; }
        check("SQLite rejects TimePoint::min()/max() (outside R) with StorageError",
              minThrew && maxThrew);
    }

    std::printf("FAILURES=%d\n", t_failures);
    return t_failures == 0 ? 0 : 1;
}
