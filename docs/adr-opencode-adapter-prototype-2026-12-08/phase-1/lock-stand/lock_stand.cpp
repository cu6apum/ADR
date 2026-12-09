// lock_stand.cpp — минимальный тестовый стенд протокола взаимного исключения
// директорий назначения (блокировка + журнал).
//
// Фаза 1, артефакт 3 плана (PROTOTYPE-PLAN.md, §3.4 и §6).
// Стенд испытывает семантику уровня ОС (flock(2), идентичность device/inode,
// канонизация пути) и порядок операций протокола. Это не адаптер: журнал —
// строчный файл вместо SQLite, удержание — сон вместо реальной работы.
//
// Сборка: clang++ -std=c++20 -Wall -Wextra -Wpedantic -Wconversion -Wshadow
//
// Подкоманды:
//   holder <workdir> <journal> <holdSeconds> [--gap gapSeconds]
//       Захватить блокировку директории и удерживать holdSeconds секунд.
//       --gap N: пропустить N секунд между захватом и регистрацией в журнале
//       (искусственное окно регистрации — сценарий гонки).
//       Периодически сверяет путь с удерживаемым объектом (device/inode);
//       при несовпадении — блокировка нарушена, эскалация, выход с кодом 4.
//   instance <workdir> <journal> [--hold holdSeconds]
//       Запустить экземпляр адаптера по протоколу:
//       канонизация → открытие файла блокировки → fstat → сверка с журналом →
//       попытка flock → регистрация → старт.
//       Коды: 0 — стартовал; 2 — отказ, блокировка нарушена (несовпадение
//       device/inode с журналом), эскалация; 3 — отказ, блокировка занята.
//
// Файл блокировки: <каноническая директория>/.adr-lock — создаётся один раз,
// стенд никогда его не удаляет и не пересоздаёт (запрет по §3.4).
//
// Журнал (строчный формат, разделитель — табуляция):
//   active<TAB>dir<TAB>dev<TAB>ino<TAB>pid<TAB>tsMs

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

namespace fs = std::filesystem;

namespace {

constexpr int kExitUsage = 1;
constexpr int kExitLockBroken = 2;  // instance: отказ, эскалация (подмена файла)
constexpr int kExitRefusedHeld = 3; // instance/holder: блокировка занята
constexpr int kExitEscalated = 4;   // holder: сверка обнаружила подмену, эскалация
constexpr int kReconcileEveryMs = 200;

struct Entry {
    std::string dir;
    unsigned long long dev = 0;
    unsigned long long ino = 0;
    long pid = 0;
    long long tsMs = 0;
};

[[nodiscard]] long long nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::system_clock::now().time_since_epoch())
        .count();
}

[[nodiscard]] fs::path lockPathFor(const fs::path& canonicalDir) {
    return canonicalDir / ".adr-lock";
}

[[nodiscard]] std::vector<std::string> splitTabs(const std::string& s) {
    std::vector<std::string> parts;
    std::string cur;
    for (char c : s) {
        if (c == '\t') {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    parts.push_back(cur);
    return parts;
}

[[nodiscard]] std::vector<Entry> readJournal(const fs::path& journalPath) {
    std::vector<Entry> out;
    std::ifstream in(journalPath);
    if (!in) return out;
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("active\t", 0) != 0) continue;
        auto p = splitTabs(line);
        if (p.size() != 6) continue;
        Entry e;
        e.dir = p[1];
        e.dev = std::strtoull(p[2].c_str(), nullptr, 10);
        e.ino = std::strtoull(p[3].c_str(), nullptr, 10);
        e.pid = std::strtol(p[4].c_str(), nullptr, 10);
        e.tsMs = std::strtoll(p[5].c_str(), nullptr, 10);
        out.push_back(e);
    }
    return out;
}

void writeJournal(const fs::path& journalPath, const std::vector<Entry>& entries) {
    std::ofstream out(journalPath, std::ios::trunc);
    for (const auto& e : entries) {
        out << "active\t" << e.dir << '\t' << e.dev << '\t' << e.ino << '\t' << e.pid
            << '\t' << e.tsMs << '\n';
    }
}

[[nodiscard]] std::optional<Entry> findActive(const fs::path& journalPath,
                                              const std::string& dir) {
    for (const auto& e : readJournal(journalPath)) {
        if (e.dir == dir) return e;
    }
    return std::nullopt;
}

void upsertActive(const fs::path& journalPath, const Entry& entry) {
    std::vector<Entry> all;
    for (auto& e : readJournal(journalPath)) {
        if (e.dir != entry.dir) all.push_back(e);
    }
    all.push_back(entry);
    writeJournal(journalPath, all);
}

void removeActive(const fs::path& journalPath, const std::string& dir) {
    std::vector<Entry> all;
    for (auto& e : readJournal(journalPath)) {
        if (e.dir != dir) all.push_back(e);
    }
    writeJournal(journalPath, all);
}

[[nodiscard]] int openLockFile(const fs::path& lockPath) {
    // Файл создаётся один раз; никогда не удаляется и не пересоздаётся (§3.4).
    return ::open(lockPath.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
}

[[nodiscard]] bool sameObject(unsigned long long dev1, unsigned long long ino1,
                              unsigned long long dev2, unsigned long long ino2) {
    return dev1 == dev2 && ino1 == ino2;
}

int runHolder(int argc, char** argv) {
    // holder <workdir> <journal> <holdSeconds> [--gap gapSeconds]
    if (argc != 4 && argc != 6) {
        std::cerr << "usage: holder <workdir> <journal> <holdSeconds> [--gap gapSeconds]\n";
        return kExitUsage;
    }
    long holdSeconds = std::strtol(argv[3], nullptr, 10);
    long gapSeconds = 0;
    if (argc == 6) {
        if (std::strcmp(argv[4], "--gap") != 0) {
            std::cerr << "expected --gap\n";
            return kExitUsage;
        }
        gapSeconds = std::strtol(argv[5], nullptr, 10);
    }

    fs::path canonical = fs::canonical(argv[1]);
    fs::path journalPath(argv[2]);
    fs::path lockPath = lockPathFor(canonical);

    int fd = openLockFile(lockPath);
    if (fd < 0) {
        std::perror("open lock file");
        return kExitUsage;
    }
    if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
        std::cout << "HOLDER-REFUSED dir=" << canonical << " errno=" << errno << '\n';
        ::close(fd);
        return kExitRefusedHeld;
    }

    struct stat st = {};
    if (::fstat(fd, &st) != 0) {
        std::perror("fstat");
        ::close(fd);
        return kExitUsage;
    }
    const unsigned long long heldDev = static_cast<unsigned long long>(st.st_dev);
    const unsigned long long heldIno = static_cast<unsigned long long>(st.st_ino);

    std::cout << "HOLDER-ACQUIRED dir=" << canonical << " dev=" << heldDev << " ino="
              << heldIno << " pid=" << ::getpid() << '\n';

    if (gapSeconds > 0) {
        // Искусственное окно регистрации: захват состоялся, журнал ещё пуст.
        std::cout << "HOLDER-GAP-BEGIN not-registered-for " << gapSeconds << "s\n";
        std::this_thread::sleep_for(std::chrono::seconds(gapSeconds));
        std::cout << "HOLDER-GAP-END\n";
    }

    Entry entry;
    entry.dir = canonical.string();
    entry.dev = heldDev;
    entry.ino = heldIno;
    entry.pid = static_cast<long>(::getpid());
    entry.tsMs = nowMs();
    upsertActive(journalPath, entry);
    std::cout << "HOLDER-REGISTERED dev=" << heldDev << " ino=" << heldIno << '\n';

    // Удержание со сверкой: путь должен указывать на тот же объект.
    const long long deadline = nowMs() + holdSeconds * 1000;
    while (nowMs() < deadline) {
        struct stat pathSt = {};
        if (::stat(lockPath.c_str(), &pathSt) != 0) {
            std::cout << "HOLDER-RECONCILE-BROKEN reason=path-vanished pid=" << ::getpid()
                      << '\n';
            std::cout << "HOLDER-ESCALATE lock-broken\n";
            removeActive(journalPath, canonical.string());
            ::close(fd);
            return kExitEscalated;
        }
        const unsigned long long pathDev = static_cast<unsigned long long>(pathSt.st_dev);
        const unsigned long long pathIno = static_cast<unsigned long long>(pathSt.st_ino);
        if (!sameObject(pathDev, pathIno, heldDev, heldIno)) {
            std::cout << "HOLDER-RECONCILE-BROKEN path-dev=" << pathDev << " path-ino="
                      << pathIno << " held-dev=" << heldDev << " held-ino=" << heldIno
                      << '\n';
            std::cout << "HOLDER-ESCALATE lock-broken\n";
            removeActive(journalPath, canonical.string());
            ::close(fd);
            return kExitEscalated;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(kReconcileEveryMs));
    }

    removeActive(journalPath, canonical.string());
    std::cout << "HOLDER-RELEASED dir=" << canonical << '\n';
    ::close(fd);
    return 0;
}

int runInstance(int argc, char** argv) {
    // instance <workdir> <journal> [--hold holdSeconds]
    if (argc != 3 && argc != 5) {
        std::cerr << "usage: instance <workdir> <journal> [--hold holdSeconds]\n";
        return kExitUsage;
    }
    long holdSeconds = 0;
    if (argc == 5) {
        if (std::strcmp(argv[3], "--hold") != 0) {
            std::cerr << "expected --hold\n";
            return kExitUsage;
        }
        holdSeconds = std::strtol(argv[4], nullptr, 10);
    }

    fs::path canonical = fs::canonical(argv[1]);
    fs::path journalPath(argv[2]);
    fs::path lockPath = lockPathFor(canonical);

    // Шаг 1–2: канонизация выполнена; открытие файла блокировки.
    int fd = openLockFile(lockPath);
    if (fd < 0) {
        std::perror("open lock file");
        return kExitUsage;
    }
    struct stat st = {};
    if (::fstat(fd, &st) != 0) {
        std::perror("fstat");
        ::close(fd);
        return kExitUsage;
    }
    const unsigned long long openDev = static_cast<unsigned long long>(st.st_dev);
    const unsigned long long openIno = static_cast<unsigned long long>(st.st_ino);

    // Шаг 3–4: сверка с журналом об активном назначении той же директории.
    const auto active = findActive(journalPath, canonical.string());
    if (active.has_value()) {
        if (!sameObject(active->dev, active->ino, openDev, openIno)) {
            std::cout << "INSTANCE-REFUSED lock-broken journal-dev=" << active->dev
                      << " journal-ino=" << active->ino << " open-dev=" << openDev
                      << " open-ino=" << openIno << '\n';
            std::cout << "INSTANCE-ESCALATE\n";
            ::close(fd);
            return kExitLockBroken;
        }
        // Идентичность совпадает — пробуем захват.
        if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
            std::cout << "INSTANCE-REFUSED held journal-ino=" << active->ino
                      << " open-ino=" << openIno << '\n';
            ::close(fd);
            return kExitRefusedHeld;
        }
        Entry entry;
        entry.dir = canonical.string();
        entry.dev = openDev;
        entry.ino = openIno;
        entry.pid = static_cast<long>(::getpid());
        entry.tsMs = nowMs();
        upsertActive(journalPath, entry);
        std::cout << "INSTANCE-STARTED registered dev=" << openDev << " ino=" << openIno
                  << " (journal identity matched)\n";
        if (holdSeconds > 0) std::this_thread::sleep_for(std::chrono::seconds(holdSeconds));
        removeActive(journalPath, canonical.string());
        ::close(fd);
        return 0;
    }

    // Шаг 5–6: записей в журнале нет — захват и регистрация.
    if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
        std::cout << "INSTANCE-REFUSED held-nojournal open-ino=" << openIno << '\n';
        ::close(fd);
        return kExitRefusedHeld;
    }
    Entry entry;
    entry.dir = canonical.string();
    entry.dev = openDev;
    entry.ino = openIno;
    entry.pid = static_cast<long>(::getpid());
    entry.tsMs = nowMs();
    upsertActive(journalPath, entry);
    std::cout << "INSTANCE-STARTED registered dev=" << openDev << " ino=" << openIno
              << " (no prior journal entry)\n";
    if (holdSeconds > 0) std::this_thread::sleep_for(std::chrono::seconds(holdSeconds));
    removeActive(journalPath, canonical.string());
    ::close(fd);
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: lock_stand <holder|instance> ...\n";
        return kExitUsage;
    }
    const std::string cmd = argv[1];
    try {
        if (cmd == "holder") return runHolder(argc - 1, argv + 1);
        if (cmd == "instance") return runInstance(argc - 1, argv + 1);
    } catch (const fs::filesystem_error& e) {
        std::cerr << "filesystem error: " << e.what() << '\n';
        return kExitUsage;
    }
    std::cerr << "unknown command: " << cmd << '\n';
    return kExitUsage;
}
