#include "result_store.hpp"
#include "result_store_test_support.hpp"

#include <sqlite3.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

namespace adr::result {

namespace {

using Clock = std::chrono::system_clock;

// ---------------------------------------------------------------------------
// Хелперы SQLite — конвенции SQLiteTaskRepository (src/repo):
// close_v2 при уничтожении, сообщение об ошибке копируется ДО finalize
// (finalize меняет состояние ошибки соединения), RAII-guard для statements.
// ---------------------------------------------------------------------------

void closeConnection(sqlite3* conn) noexcept
{
    if (conn != nullptr) {
        sqlite3_close_v2(conn);
    }
}

std::string lastError(sqlite3* conn)
{
    // sqlite3_errmsg(nullptr) не определён — raw может быть нулевым при
    // ошибке выделения памяти, поэтому проверяем указатель до вызова.
    if (conn == nullptr) {
        return "unknown SQLite error";
    }
    const char* msg = sqlite3_errmsg(conn);
    return msg != nullptr ? std::string{msg} : std::string{"unknown SQLite error"};
}

// ---------------------------------------------------------------------------
// Валидация входных данных (категория 1 — C5 §4.1, §5.1; дизайн §4.3, §8).
// ---------------------------------------------------------------------------

// Установленное соглашение ADR о текстовой валидности (ADR-CONTRACT-001
// §3.4; ADR-CONTRACT-003 §5.1): непусто и не состоит только из пробелов.
bool isBlank(std::string_view s) noexcept
{
    return std::all_of(s.begin(), s.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
}

void validateTaskId(const std::string& taskId)
{
    if (taskId.empty() || isBlank(taskId)) {
        throw std::invalid_argument("task_id must not be empty or whitespace");
    }
}

// Соответствие kind↔response_text (дизайн §4.3; Owner decision UQ-1 /
// Reading A — strict): Succeeded требует текст; ProviderUnavailable требует
// его отсутствия; ProviderError допускает оба. Невалидный record отклоняется
// ДО любой попытки персистентации (C5 §5.1). Проверка структурная
// (presence/absence), содержимое никогда не интерпретируется (C5 §2.3).
void validateOutcomeText(Outcome outcome,
                         const std::optional<std::string>& responseText)
{
    switch (outcome) {
        case Outcome::Succeeded:
            if (!responseText.has_value()) {
                throw std::invalid_argument(
                    "Succeeded outcome requires response text");
            }
            return;
        case Outcome::ProviderError:
            // Текст допустим и при отсутствии (C5 §3.2).
            return;
        case Outcome::ProviderUnavailable:
            if (responseText.has_value()) {
                throw std::invalid_argument(
                    "ProviderUnavailable outcome requires absent response text");
            }
            return;
    }
    // Достижимо только для значения вне трёх перечисленных видов
    // (static_cast<Outcome>(n) со стороны вызывающей стороны): malformed
    // record — категория 1, отклоняется до персистентации.
    throw std::invalid_argument("unknown Outcome value");
}

// Десериализация outcome (дизайн §5.3, C2): явный switch, именующий каждый
// enumerator для 0/1/2 — никогда неявная последовательная нумерация.
// Значение вне {0,1,2} — internal defect (категория 5): fail-fast, запись
// никогда не фабрикуется (C5 §5.4; дизайн §5.6).
Outcome outcomeFromInteger(std::int64_t value)
{
    switch (value) {
        case 0: return Outcome::Succeeded;
        case 1: return Outcome::ProviderError;
        case 2: return Outcome::ProviderUnavailable;
        default: throw ResultStoreError("unknown outcome value in database");
    }
}

// ---------------------------------------------------------------------------
// Конвертация времени — copied code pattern из слоя SQLite репозитория
// (дизайн §3.1: конвенция хранения, не зависимость). time_point ↔ signed
// epoch nanoseconds (int64); конвертация точная: sub-nanosecond precision
// и значения вне диапазона int64 отклоняются (ResultStoreError).
// ---------------------------------------------------------------------------

std::int64_t toNanos(Clock::time_point tp)
{
    using Native = Clock::duration;
    using Rep = Native::rep;

    static_assert(std::is_integral_v<Rep>, "clock duration rep must be integral");
    static_assert(std::is_signed_v<Rep>, "clock duration rep must be signed");
    static_assert(sizeof(Rep) <= sizeof(std::int64_t),
                  "clock duration rep must not exceed 64 bits");
    static_assert(sizeof(std::intmax_t) <= sizeof(std::int64_t),
                  "std::ratio width not supported");

    constexpr std::uint64_t kMaxMag = std::uint64_t{1} << 63;   // 2^63
    constexpr std::uint64_t kNanosPerSec = 1'000'000'000ULL;

    const Rep count = tp.time_since_epoch().count();

    //Magnitude в беззнаковом пространстве; two's-complement форма избегает
    //непосредственного negate INT64_MIN.
    const std::uint64_t magCount = (count < 0)
        ? (static_cast<std::uint64_t>(~static_cast<std::uint64_t>(count)) + 1u)
        : static_cast<std::uint64_t>(count);

    const std::uint64_t num = static_cast<std::uint64_t>(Native::period::num);
    const std::uint64_t den = static_cast<std::uint64_t>(Native::period::den);

    // Знаменатель сокращается с каждым множителем до умножения (gcd).
    std::uint64_t a = magCount;
    std::uint64_t b = num;
    std::uint64_t c = kNanosPerSec;
    std::uint64_t d = den;

    auto cancel = [](std::uint64_t& x, std::uint64_t& denom) {
        const std::uint64_t g = std::gcd(x, denom);
        x /= g;
        denom /= g;
    };
    cancel(a, d);
    cancel(b, d);
    cancel(c, d);

    // Точность: целый набор наносекунд требует полного сокращения знаменателя.
    if (d != 1) {
        throw ResultStoreError(
            "timestamp carries precision finer than one nanosecond");
    }

    std::uint64_t mag = 0;
    auto checkedMul = [](std::uint64_t x, std::uint64_t y, std::uint64_t maxMag,
                         std::uint64_t& out) -> bool {
        if (x == 0 || y == 0) {
            out = 0;
            return true;
        }
        if (x > maxMag / y) {
            return false;
        }
        out = x * y;
        return true;
    };

    if (!checkedMul(a, b, kMaxMag, mag) || !checkedMul(mag, c, kMaxMag, mag)) {
        throw ResultStoreError(
            "timestamp is out of the representable nanosecond range");
    }

    if (count >= 0) {
        if (mag > kMaxMag - 1) {
            throw ResultStoreError(
                "timestamp is out of the representable nanosecond range");
        }
        return static_cast<std::int64_t>(mag);
    }
    if (mag == kMaxMag) {
        return std::numeric_limits<std::int64_t>::min();
    }
    return -static_cast<std::int64_t>(mag);
}

Clock::time_point fromNanos(std::int64_t nanos)
{
    using Native = Clock::duration;
    using Rep = Native::rep;

    static_assert(std::is_integral_v<Rep>, "clock duration rep must be integral");
    static_assert(std::is_signed_v<Rep>, "clock duration rep must be signed");
    static_assert(sizeof(Rep) <= sizeof(std::int64_t),
                  "clock duration rep must not exceed 64 bits");
    static_assert(sizeof(std::intmax_t) <= sizeof(std::int64_t),
                  "std::ratio width not supported");

    constexpr std::uint64_t kNanosPerSec = 1'000'000'000ULL;

    std::uint64_t numA = (nanos < 0)
        ? (static_cast<std::uint64_t>(~static_cast<std::uint64_t>(nanos)) + 1u)
        : static_cast<std::uint64_t>(nanos);
    std::uint64_t numB = static_cast<std::uint64_t>(Native::period::den);
    std::uint64_t denA = static_cast<std::uint64_t>(Native::period::num);
    std::uint64_t denB = kNanosPerSec;

    auto cancel = [](std::uint64_t& x, std::uint64_t& d) {
        const std::uint64_t g = std::gcd(x, d);
        x /= g;
        d /= g;
    };
    cancel(denA, numA);
    cancel(denA, numB);
    cancel(denB, numA);
    cancel(denB, numB);

    if (denA != 1 || denB != 1) {
        throw ResultStoreError(
            "timestamp carries precision finer than the native clock allows");
    }

    constexpr std::uint64_t kMaxMag =
        std::uint64_t{1} << std::numeric_limits<Rep>::digits;

    std::uint64_t mag = 0;
    auto checkedMul = [](std::uint64_t x, std::uint64_t y, std::uint64_t maxMag,
                         std::uint64_t& out) -> bool {
        if (x == 0 || y == 0) {
            out = 0;
            return true;
        }
        if (x > maxMag / y) {
            return false;
        }
        out = x * y;
        return true;
    };
    if (!checkedMul(numA, numB, kMaxMag, mag)) {
        throw ResultStoreError(
            "timestamp is out of the representable native range");
    }

    if (nanos < 0) {
        if (mag == kMaxMag) {
            return Clock::time_point{Native{
                std::numeric_limits<Rep>::min()}};
        }
        return Clock::time_point{
            Native{-static_cast<Rep>(mag)}};
    }
    if (mag > kMaxMag - 1) {
        throw ResultStoreError(
            "timestamp is out of the representable native range");
    }
    return Clock::time_point{Native{static_cast<Rep>(mag)}};
}

// Источник времени для production (дизайн §4.4): публичный конструктор всегда
// использует системные часы; controlled clock подаётся только test seam.
Clock::time_point systemClockNow()
{
    return Clock::now();
}

// ---------------------------------------------------------------------------
// Канонический парсинг ResultReference (дизайн §4.2, §6.3).
// Каноническая форма: [1-9][0-9]* — цифры ASCII, без ведущих нулей, без
// знака, без пробелов. Любая неканоническая или непредставимая форма
// (переполнение int64) → nullopt → NotFound (нормальный исход, не ошибка;
// C5 §4.1: для getByReference нет precondition). Парсинг range-checked —
// никогда через undefined behaviour.
// ---------------------------------------------------------------------------

std::optional<std::int64_t> parseCanonicalReference(const std::string& ref)
{
    if (ref.empty()) {
        return std::nullopt;
    }
    // Первый символ — '1'..'9': отсекает "0", "007", знак, пробел, не-цифры.
    if (ref[0] < '1' || ref[0] > '9') {
        return std::nullopt;
    }
    std::int64_t acc = 0;
    constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
    for (const char c : ref) {
        if (c < '0' || c > '9') {
            return std::nullopt;
        }
        const std::int64_t digit = static_cast<std::int64_t>(c - '0');
        // acc*10 + digit должно влезть в int64 — проверка до умножения.
        if (acc > (kMax - digit) / 10) {
            return std::nullopt;   // переполнение — значение непредставимо как rowid
        }
        acc = acc * 10 + digit;
    }
    return acc;
}

// Сравнение declared types без учёта регистра ASCII (дизайн §5.7: проверка
// соответствия типов; регистр — факт записи схемы, не семантика affinity).
bool typeEqualsIgnoreCase(std::string_view a, std::string_view b)
{
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        const unsigned char ca = static_cast<unsigned char>(a[i]);
        const unsigned char cb = static_cast<unsigned char>(b[i]);
        if (std::tolower(ca) != std::tolower(cb)) {
            return false;
        }
    }
    return true;
}

} // namespace

// ---------------------------------------------------------------------------
// PImpl: полное определение реализации и удержание sqlite3* (паттерн
// SQLiteTaskRepository). Всё, что зависит от SQLite, живёт здесь.
// ---------------------------------------------------------------------------

struct ResultStore::Impl {
    // Только ResultStore обращается к этой внутренней реализации (паттерн
    // SQLiteTaskRepository::Impl).
    friend class adr::result::ResultStore;

    // Владение соединением по RAII: deleter вызывает sqlite3_close_v2.
    std::unique_ptr<sqlite3, decltype(&closeConnection)> conn{nullptr, closeConnection};

    // Источник времени (дизайн §4.4): function pointer, production default —
    // системные часы; controlled clock — только через test seam.
    Clock::time_point (*now)();

    Impl(std::string databasePath, Clock::time_point (*clockFn)())
    {
        // Категория 1: валидация пути ДО любой работы с SQLite (дизайн §8).
        if (databasePath.empty() || isBlank(databasePath)) {
            throw std::invalid_argument(
                "database path must not be empty or whitespace");
        }
        now = clockFn;

        // Fresh file (не существует) → инициализация схемы; существующий →
        // проверка версии и conformance (дизайн §5.6–§5.7).
        std::error_code ec;
        const bool existed = std::filesystem::exists(databasePath, ec);
        if (ec) {
            throw ResultStoreError("cannot inspect database path '" +
                                   databasePath + "': " + ec.message());
        }

        sqlite3* raw = nullptr;
        const int rc = sqlite3_open_v2(
            databasePath.c_str(), &raw,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
        if (rc != SQLITE_OK) {
            // Сообщение копируется ДО закрытия — иначе use-after-close.
            const std::string err = lastError(raw);
            closeConnection(raw);
            throw ResultStoreError(
                "failed to open database '" + databasePath + "': " + err);
        }
        conn.reset(raw);

        if (!existed) {
            initSchemaV1();
        } else {
            const std::int64_t version = readUserVersion();
            if (version != 1) {
                // Существующая БД с иной версией отклоняется: без миграции,
                // без перезаписи (дизайн §5.6; C5 §7 — схема приватна).
                throw ResultStoreError(
                    "unsupported database schema version: " +
                    std::to_string(version));
            }
            validateSchemaV1();
        }
    }

    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;

private:
    // Читает PRAGMA user_version. SQLITE_ROW — единственный допустимый
    // результат step; SQLITE_DONE (или иное) — ошибка: для не-БД-файла
    // PRAGMA падает с SQLITE_NOTADB. Сообщение сохраняется до finalize.
    std::int64_t readUserVersion()
    {
        sqlite3_stmt* stmt = nullptr;
        const int prc = sqlite3_prepare_v2(
            conn.get(), "PRAGMA user_version;", -1, &stmt, nullptr);
        if (prc != SQLITE_OK) {
            const std::string err = lastError(conn.get());
            if (stmt != nullptr) {
                sqlite3_finalize(stmt);
            }
            throw ResultStoreError("cannot read schema version: " + err);
        }

        const int step_rc = sqlite3_step(stmt);
        if (step_rc != SQLITE_ROW) {
            const std::string err = lastError(conn.get());
            sqlite3_finalize(stmt);
            throw ResultStoreError("cannot read schema version: " + err);
        }

        const std::int64_t version = sqlite3_column_int64(stmt, 0);

        const int fin_rc = sqlite3_finalize(stmt);
        if (fin_rc != SQLITE_OK) {
            throw ResultStoreError(
                "cannot finalize schema version query: " + lastError(conn.get()));
        }
        return version;
    }

    // Инициализация схемы свежего файла: одна явная транзакция
    // (CREATE TABLE, CREATE INDEX, PRAGMA user_version = 1, COMMIT) —
    // паттерн миграции SQLiteTaskRepository с сохранением первоначальной
    // ошибки при сбое COMMIT (дизайн §5.6).
    void initSchemaV1()
    {
        const char* createTable =
            "CREATE TABLE results ("
            "  id              INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  task_id         TEXT    NOT NULL,"
            "  outcome         INTEGER NOT NULL,"
            "  response_text   TEXT,"
            "  provider_identity TEXT,"
            "  created_at_ns   INTEGER NOT NULL"
            ");";
        const char* createIndex =
            "CREATE INDEX idx_results_task_id ON results (task_id);";

        int rc = sqlite3_exec(conn.get(), "BEGIN;", nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            throw ResultStoreError(
                "cannot begin schema initialisation: " + lastError(conn.get()));
        }

        rc = sqlite3_exec(conn.get(), createTable, nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            const std::string original = lastError(conn.get());
            rollback();
            throw ResultStoreError("cannot create table results: " + original);
        }

        rc = sqlite3_exec(conn.get(), createIndex, nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            const std::string original = lastError(conn.get());
            rollback();
            throw ResultStoreError("cannot create index idx_results_task_id: " + original);
        }

        rc = sqlite3_exec(conn.get(), "PRAGMA user_version = 1;", nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            const std::string original = lastError(conn.get());
            rollback();
            throw ResultStoreError("cannot set schema version: " + original);
        }

        // COMMIT — последним; при сбое первоначальная ошибка сохраняется.
        rc = sqlite3_exec(conn.get(), "COMMIT;", nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            const std::string original = lastError(conn.get());
            rollback();
            throw ResultStoreError("cannot commit schema initialisation: " + original);
        }
    }

    // Минимальная проверка соответствия существующей схемы (дизайн §5.7):
    // таблица results; шесть ожидаемых столбцов (имена, declared types,
    // nullability); единственный столбец первичного ключа — id; индексы по task_id:
    // хотя бы один неуникальный и ни одного UNIQUE (явного или autoindex
    // от inline UNIQUE constraint). Любое несоответствие → ResultStoreError;
    // БД не исправляется и не перезаписывается. Проверка подтверждает только
    // присутствие/соответствие ожидаемых структур — дополнительные объекты
    // (например, trigger, planted тестом) проверку не ломают.
    void validateSchemaV1()
    {
        struct ColumnInfo {
            std::string name;
            std::string type;
            int notnull;
            int pk;
        };
        std::vector<ColumnInfo> columns;

        sqlite3_stmt* stmt = nullptr;
        const int prc = sqlite3_prepare_v2(
            conn.get(), "PRAGMA table_info(results);", -1, &stmt, nullptr);
        if (prc != SQLITE_OK) {
            const std::string err = lastError(conn.get());
            if (stmt != nullptr) { sqlite3_finalize(stmt); }
            throw ResultStoreError("cannot read table info: " + err);
        }
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> guard{
            stmt, sqlite3_finalize};

        while (true) {
            const int step_rc = sqlite3_step(stmt);
            if (step_rc == SQLITE_DONE) {
                break;
            }
            if (step_rc != SQLITE_ROW) {
                throw ResultStoreError(
                    "cannot read table info: " + lastError(conn.get()));
            }
            const char* namePtr =
                reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            const char* typePtr =
                reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            ColumnInfo info;
            info.name = (namePtr != nullptr)
                ? std::string{namePtr, static_cast<std::size_t>(sqlite3_column_bytes(stmt, 1))}
                : std::string{};
            info.type = (typePtr != nullptr)
                ? std::string{typePtr, static_cast<std::size_t>(sqlite3_column_bytes(stmt, 2))}
                : std::string{};
            info.notnull = sqlite3_column_int(stmt, 3);
            info.pk = sqlite3_column_int(stmt, 5);
            columns.push_back(std::move(info));
        }

        if (columns.empty()) {
            // user_version = 1, но таблицы results нет — несоответствие.
            throw ResultStoreError("schema mismatch: table 'results' is missing");
        }

        const auto findColumn = [&columns](const std::string& name) -> const ColumnInfo* {
            for (const ColumnInfo& col : columns) {
                if (col.name == name) {
                    return &col;
                }
            }
            return nullptr;
        };

        // Ожидаемые столбцы: имя, declared type (без учёта регистра), notnull.
        struct ExpectedColumn {
            const char* name;
            const char* type;
            int notnull;      // -1 = не проверяется (id: rowid alias)
            int pk;           // -1 = не проверяется; 1 = единственный pk
        };
        const ExpectedColumn expected[] = {
            {"id",              "INTEGER", -1,  1},
            {"task_id",         "TEXT",     1, -1},
            {"outcome",         "INTEGER",  1, -1},
            {"response_text",   "TEXT",     0, -1},
            {"provider_identity", "TEXT",   0, -1},
            {"created_at_ns",   "INTEGER",  1, -1},
        };

        for (const ExpectedColumn& exp : expected) {
            const ColumnInfo* col = findColumn(exp.name);
            if (col == nullptr) {
                throw ResultStoreError(std::string("schema mismatch: column '") +
                                       exp.name + "' is missing");
            }
            if (!typeEqualsIgnoreCase(col->type, exp.type)) {
                throw ResultStoreError(std::string("schema mismatch: column '") +
                                       exp.name + "' has unexpected type");
            }
            if (exp.notnull >= 0 && col->notnull != exp.notnull) {
                throw ResultStoreError(std::string("schema mismatch: column '") +
                                       exp.name + "' nullability differs");
            }
        }

        // Единственный столбец первичного ключа — id (дизайн §5.7).
        int pkCount = 0;
        const ColumnInfo* pkColumn = nullptr;
        for (const ColumnInfo& col : columns) {
            if (col.pk > 0) {
                ++pkCount;
                pkColumn = &col;
            }
        }
        if (pkCount != 1 || pkColumn == nullptr || pkColumn->name != "id") {
            throw ResultStoreError(
                "schema mismatch: primary key must be the single column 'id'");
        }

        // Индексы по task_id (дизайн §5.7, F2): хотя бы один неуникальный;
        // ни одного UNIQUE (явный или autoindex от inline UNIQUE constraint —
        // автоматические индексы присутствуют в index_list наравне с обычными).
        bool hasNonUniqueTaskIndex = false;
        sqlite3_stmt* idxStmt = nullptr;
        const int iprc = sqlite3_prepare_v2(
            conn.get(), "PRAGMA index_list(results);", -1, &idxStmt, nullptr);
        if (iprc != SQLITE_OK) {
            const std::string err = lastError(conn.get());
            if (idxStmt != nullptr) { sqlite3_finalize(idxStmt); }
            throw ResultStoreError("cannot read index list: " + err);
        }
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> idxGuard{
            idxStmt, sqlite3_finalize};

        while (true) {
            const int step_rc = sqlite3_step(idxStmt);
            if (step_rc == SQLITE_DONE) {
                break;
            }
            if (step_rc != SQLITE_ROW) {
                throw ResultStoreError(
                    "cannot read index list: " + lastError(conn.get()));
            }
            const char* idxNamePtr =
                reinterpret_cast<const char*>(sqlite3_column_text(idxStmt, 1));
            if (idxNamePtr == nullptr) {
                throw ResultStoreError("cannot read index name");
            }
            const std::string idxName{
                idxNamePtr, static_cast<std::size_t>(sqlite3_column_bytes(idxStmt, 1))};
            const bool unique = sqlite3_column_int(idxStmt, 2) != 0;

            // Столбцы индекса — PRAGMA index_info с quoted string literal
            // (%q экранирует; имя индекса — идентификатор из метаданных SQLite).
            char* quoted = sqlite3_mprintf("%q", idxName.c_str());
            if (quoted == nullptr) {
                throw ResultStoreError("cannot format index name");
            }
            const std::string infoSql =
                std::string("PRAGMA index_info(") + quoted + ");";
            sqlite3_free(quoted);

            sqlite3_stmt* colStmt = nullptr;
            const int cprc = sqlite3_prepare_v2(
                conn.get(), infoSql.c_str(), -1, &colStmt, nullptr);
            if (cprc != SQLITE_OK) {
                const std::string err = lastError(conn.get());
                if (colStmt != nullptr) { sqlite3_finalize(colStmt); }
                throw ResultStoreError("cannot read index info: " + err);
            }
            std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> colGuard{
                colStmt, sqlite3_finalize};

            bool coversTaskId = false;
            while (true) {
                const int cstep = sqlite3_step(colStmt);
                if (cstep == SQLITE_DONE) {
                    break;
                }
                if (cstep != SQLITE_ROW) {
                    throw ResultStoreError(
                        "cannot read index info: " + lastError(conn.get()));
                }
                const char* colNamePtr =
                    reinterpret_cast<const char*>(sqlite3_column_text(colStmt, 2));
                if (colNamePtr != nullptr &&
                    std::string_view{colNamePtr,
                        static_cast<std::size_t>(sqlite3_column_bytes(colStmt, 2))} == "task_id") {
                    coversTaskId = true;
                }
            }

            if (unique && coversTaskId) {
                // Индекс UNIQUE по task_id противоречит кардинальности
                // «несколько результатов на Task» (C5 §3.1) — отклоняется.
                throw ResultStoreError(
                    "schema mismatch: UNIQUE index over 'task_id' contradicts "
                    "multiple-results-per-Task cardinality");
            }
            if (!unique && coversTaskId) {
                hasNonUniqueTaskIndex = true;
            }
        }

        if (!hasNonUniqueTaskIndex) {
            throw ResultStoreError(
                "schema mismatch: no non-unique index over 'task_id'");
        }
    }

    void rollback() noexcept
    {
        // Best-effort: соединение всё равно будет закрыто, а первоначальная
        // ошибка сообщается вызывающей стороной, а не здесь.
        sqlite3_exec(conn.get(), "ROLLBACK;", nullptr, nullptr, nullptr);
    }

    // Привязка std::string как текста с явной байтовой длиной (конвенция
    // репозитория): точная длина сохраняет встроенные NUL; SQLITE_TRANSIENT —
    // SQLite копирует байты; длина проверяется на влезание в int API.
    void bindText(sqlite3_stmt* stmt, int col, const std::string& value)
    {
        const std::size_t len = value.size();
        if (len > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            throw ResultStoreError("value is too long to bind to SQLite");
        }
        const int rc = sqlite3_bind_text(
            stmt, col, value.data(), static_cast<int>(len), SQLITE_TRANSIENT);
        if (rc != SQLITE_OK) {
            throw ResultStoreError("cannot bind text: " + lastError(conn.get()));
        }
    }

    void bindInt64(sqlite3_stmt* stmt, int col, std::int64_t value)
    {
        const int rc = sqlite3_bind_int64(stmt, col, value);
        if (rc != SQLITE_OK) {
            throw ResultStoreError("cannot bind integer: " + lastError(conn.get()));
        }
    }

    void bindNull(sqlite3_stmt* stmt, int col)
    {
        const int rc = sqlite3_bind_null(stmt, col);
        if (rc != SQLITE_OK) {
            throw ResultStoreError("cannot bind null: " + lastError(conn.get()));
        }
    }

    // Декодирование строки результата (столбцы в фиксированном порядке:
    // 0=id, 1=task_id, 2=outcome, 3=response_text, 4=provider_identity,
    // 5=created_at_ns). Типы столбцов проверяются явно — malformed строка
    // никогда не переинтерпретируется молча (категория 5: fail-fast, запись
    // не фабрикуется; дизайн §5.6). Текст читается по явному байтовому счёту
    // (встроенные NUL сохраняются); NULL → std::nullopt. Возвращает owned
    // копию (C5 §3.4).
    StoredResult decodeRow(sqlite3_stmt* stmt)
    {
        if (sqlite3_column_type(stmt, 0) != SQLITE_INTEGER ||
            sqlite3_column_type(stmt, 1) != SQLITE_TEXT ||
            sqlite3_column_type(stmt, 2) != SQLITE_INTEGER ||
            sqlite3_column_type(stmt, 5) != SQLITE_INTEGER) {
            throw ResultStoreError(
                "unexpected column type in stored result row");
        }
        const int textType3 = sqlite3_column_type(stmt, 3);
        const int textType4 = sqlite3_column_type(stmt, 4);
        if ((textType3 != SQLITE_TEXT && textType3 != SQLITE_NULL) ||
            (textType4 != SQLITE_TEXT && textType4 != SQLITE_NULL)) {
            throw ResultStoreError(
                "unexpected column type in stored result row");
        }

        StoredResult out;

        // id → каноническая десятичная строка (rowid ≥ 1 под AUTOINCREMENT;
        // std::to_string всегда каноничен: без ведущих нулей и знака).
        const std::int64_t id = sqlite3_column_int64(stmt, 0);
        out.reference = std::to_string(id);

        // task_id — текст по явной длине.
        const char* taskPtr =
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        if (taskPtr == nullptr) {
            throw ResultStoreError(
                "cannot read text column: " + lastError(conn.get()));
        }
        out.task_id.assign(taskPtr,
            static_cast<std::size_t>(sqlite3_column_bytes(stmt, 1)));

        // outcome — явная десериализация (дизайн §5.3).
        out.outcome = outcomeFromInteger(sqlite3_column_int64(stmt, 2));

        // response_text / provider_identity — опциональный текст.
        if (textType3 == SQLITE_TEXT) {
            const char* p =
                reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
            if (p == nullptr) {
                throw ResultStoreError(
                    "cannot read text column: " + lastError(conn.get()));
            }
            out.response_text.emplace(p,
                static_cast<std::size_t>(sqlite3_column_bytes(stmt, 3)));
        }
        if (textType4 == SQLITE_TEXT) {
            const char* p =
                reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
            if (p == nullptr) {
                throw ResultStoreError(
                    "cannot read text column: " + lastError(conn.get()));
            }
            out.provider_identity.emplace(p,
                static_cast<std::size_t>(sqlite3_column_bytes(stmt, 4)));
        }

        // created_at_ns → time_point (точная конвертация; вне диапазона —
        // категория 5, fail-fast).
        out.created_at = fromNanos(sqlite3_column_int64(stmt, 5));

        return out;
    }

    // Единственный список SELECT компонента (порядок столбцов фиксирован —
    // decodeRow зависит от него).
    static constexpr const char* kSelectColumns =
        "SELECT id, task_id, outcome, response_text, provider_identity, created_at_ns "
        "FROM results ";
};

// ---------------------------------------------------------------------------
// Внешний класс.
// ---------------------------------------------------------------------------

ResultStoreError::ResultStoreError(std::string message)
    : std::runtime_error(message)
{
}

ReferenceLookup::ReferenceLookup(Kind k, std::optional<StoredResult> r)
    : kind(k), result(std::move(r))
{
}

ReferenceLookup ReferenceLookup::found(StoredResult result)
{
    return ReferenceLookup(Kind::Found, std::move(result));
}

ReferenceLookup ReferenceLookup::notFound()
{
    return ReferenceLookup(Kind::NotFound, std::nullopt);
}

// Публичный конструктор делегирует приватному с источником production
// времени (дизайн §4.4): системные часы всегда.
ResultStore::ResultStore(std::string databasePath)
    : ResultStore(std::move(databasePath), &systemClockNow)
{
}

// Приватный конструктор (test seam): controlled clock source.
ResultStore::ResultStore(std::string databasePath, Clock::time_point (*now)())
    : impl_(std::make_unique<Impl>(std::move(databasePath), now))
{
    // Если Impl бросает (открытие/схема), impl_ не инициализируется —
    // утечек нет: соединение закрыто внутри конструктора Impl.
}

// Определяется в .cpp, где Impl полный: необходимо для корректного
// вызова деструктора Impl через unique_ptr.
ResultStore::~ResultStore() = default;

ResultReference ResultStore::store(const ResultInput& record)
{
    // Категория 1 — ДО любой SQL (C5 §5.1; дизайн §4.3, §8): валидный
    // Task id и согласованное соответствие kind↔response_text.
    validateTaskId(record.task_id);
    validateOutcomeText(record.outcome, record.response_text);

    // Конверации вычисляются ДО prepare (конвенция репозитория): невалидное
    // значение бросается чисто, без side effects подготовленного statement.
    // Сериализация outcome — static_cast<int> именованного значения enum
    // (значения закреплены static_assert в заголовке; дизайн §5.3).
    const std::int64_t outcomeInt =
        static_cast<std::int64_t>(static_cast<int>(record.outcome));
    const std::int64_t createdNanos = toNanos(impl_->now());

    // Один INSERT — одна атомарная транзакция SQLite: all-or-nothing на
    // операцию (C5 §6.2; дизайн §5.4). Явной транзакции нет.
    constexpr const char* kInsertSql =
        "INSERT INTO results (task_id, outcome, response_text, provider_identity, created_at_ns)"
        " VALUES (?, ?, ?, ?, ?)";

    sqlite3_stmt* stmt = nullptr;
    const int prc = sqlite3_prepare_v2(
        impl_->conn.get(), kInsertSql, -1, &stmt, nullptr);
    if (prc != SQLITE_OK) {
        const std::string err = lastError(impl_->conn.get());
        if (stmt != nullptr) { sqlite3_finalize(stmt); }
        throw ResultStoreError("cannot prepare store: " + err);
    }
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> guard{
        stmt, sqlite3_finalize};

    impl_->bindText(stmt, 1, record.task_id);
    impl_->bindInt64(stmt, 2, outcomeInt);
    if (record.response_text.has_value()) {
        impl_->bindText(stmt, 3, *record.response_text);
    } else {
        impl_->bindNull(stmt, 3);
    }
    if (record.provider_identity.has_value()) {
        impl_->bindText(stmt, 4, *record.provider_identity);
    } else {
        impl_->bindNull(stmt, 4);
    }
    impl_->bindInt64(stmt, 5, createdNanos);

    const int rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        // Любой неуспешный result code (включая SQLITE_CONSTRAINT от
        // инъекции триггера) → ResultStoreError (дизайн §9.4, F1). Строка не
        // закоммичена; частичная запись не сообщается как сохранённая.
        const std::string err = lastError(impl_->conn.get());
        throw ResultStoreError("cannot store result: " + err);
    }

    // Reference — десятичное представление rowid (каноническая форма;
    // дизайн §4.2). Ряд закоммичен неявной транзакцией statement до
    // возврата (дизайн §5.4–§5.5).
    const sqlite3_int64 rowid = sqlite3_last_insert_rowid(impl_->conn.get());
    return std::to_string(rowid);
}

std::vector<StoredResult> ResultStore::getByTaskId(const std::string& taskId)
{
    // Категория 1 — до любого доступа (C5 §4.1, §5.1; дизайн §6.2).
    validateTaskId(taskId);

    // ORDER BY id ASC — факт реализации (детерминированность), не гарантия
    // контракта: C5 §6.5 порядка выдачи не фиксирует (дизайн §6.2).
    const std::string sql = std::string(Impl::kSelectColumns) +
        "WHERE task_id = ? ORDER BY id ASC";

    sqlite3_stmt* stmt = nullptr;
    const int prc = sqlite3_prepare_v2(
        impl_->conn.get(), sql.c_str(), -1, &stmt, nullptr);
    if (prc != SQLITE_OK) {
        const std::string err = lastError(impl_->conn.get());
        if (stmt != nullptr) { sqlite3_finalize(stmt); }
        throw ResultStoreError("cannot prepare getByTaskId: " + err);
    }
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> guard{
        stmt, sqlite3_finalize};

    impl_->bindText(stmt, 1, taskId);

    std::vector<StoredResult> results;
    while (true) {
        const int step_rc = sqlite3_step(stmt);
        if (step_rc == SQLITE_DONE) {
            break;   // пустой набор — нормальный исход (C5 §3.3)
        }
        if (step_rc != SQLITE_ROW) {
            throw ResultStoreError(
                "cannot read results by task id: " + lastError(impl_->conn.get()));
        }
        // Собственная копия каждой записи (C5 §3.4, §6.9 copy-cost model).
        results.push_back(impl_->decodeRow(stmt));
    }
    return results;
}

ReferenceLookup ResultStore::getByReference(const ResultReference& reference)
{
    // Канонический парсинг (дизайн §6.3): любая неканоническая или
    // непредставимая форма → NotFound — нормальный исход, не ошибка.
    // Для этой операции нет precondition (C5 §4.1): исключений нет.
    const std::optional<std::int64_t> parsed = parseCanonicalReference(reference);
    if (!parsed.has_value()) {
        return ReferenceLookup::notFound();
    }

    const std::string sql = std::string(Impl::kSelectColumns) +
        "WHERE id = ?";

    sqlite3_stmt* stmt = nullptr;
    const int prc = sqlite3_prepare_v2(
        impl_->conn.get(), sql.c_str(), -1, &stmt, nullptr);
    if (prc != SQLITE_OK) {
        const std::string err = lastError(impl_->conn.get());
        if (stmt != nullptr) { sqlite3_finalize(stmt); }
        throw ResultStoreError("cannot prepare getByReference: " + err);
    }
    std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> guard{
        stmt, sqlite3_finalize};

    impl_->bindInt64(stmt, 1, *parsed);

    const int step_rc = sqlite3_step(stmt);
    if (step_rc == SQLITE_DONE) {
        return ReferenceLookup::notFound();   // неизвестный reference — нормальный исход
    }
    if (step_rc != SQLITE_ROW) {
        throw ResultStoreError(
            "cannot read result by reference: " + lastError(impl_->conn.get()));
    }
    // Собственная копия записи; фабрики гарантируют инвариант при рождении (C6/F3).
    return ReferenceLookup::found(impl_->decodeRow(stmt));
}

// Внутренняя тестовая фабрика (дизайн §4.4) — friend ResultStore; определение
// здесь, где Impl полный. Публичной конфигурации часов нет.
std::unique_ptr<ResultStore> makeResultStoreForTest(
    std::string databasePath, Clock::time_point (*now)())
{
    return std::unique_ptr<ResultStore>(
        new ResultStore(std::move(databasePath), now));
}

} // namespace adr::result
