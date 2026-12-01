#include "repo/sqlite_task_repository.hpp"
#include "core/task.hpp"

#include <sqlite3.h>

#include <chrono>
#include <cstdint>
#include <limits>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace adr::repo {

namespace {

// Closes the connection with sqlite3_close_v2(). Unlike sqlite3_close(), it
// never returns SQLITE_BUSY for pending work: if there are unfinalized
// prepared statements, unclosed BLOB handles, or unfinished backups, it still
// returns SQLITE_OK but marks the connection a zombie and defers the actual
// deallocation until those objects are cleaned up. The return code is ignored
// on purpose: the destructor has no room to throw, and the handle is
// guaranteed to be deallocated eventually — unless the remaining objects are
// never finalized or closed, in which case the deferred close never happens.
void closeConnection(sqlite3* conn) noexcept
{
    if (conn != nullptr) {
        sqlite3_close_v2(conn);
    }
}

std::string lastError(sqlite3* conn)
{
    // sqlite3_errmsg(nullptr) is undefined. Guard for the case where
    // sqlite3_open_v2() fails to allocate a handle and raw stays nullptr.
    if (conn == nullptr) {
        return "unknown SQLite error";
    }
    const char* msg = sqlite3_errmsg(conn);
    return msg != nullptr ? std::string{msg} : std::string{"unknown SQLite error"};
}

// Maps a TaskStatus to an explicit, stable INTEGER used for storage. The
// mapping is written by hand (not a static_cast of the enum ordinal) so it does
// not depend on the enum's underlying values. Unknown values are rejected with
// StorageError instead of being written arbitrarily.
std::int64_t statusToInteger(adr::core::TaskStatus status)
{
    switch (status) {
        case adr::core::TaskStatus::Pending:     return 0;
        case adr::core::TaskStatus::InProgress:  return 1;
        case adr::core::TaskStatus::Blocked:     return 2;
        case adr::core::TaskStatus::Completed:   return 3;
        case adr::core::TaskStatus::Failed:      return 4;
        case adr::core::TaskStatus::Cancelled:   return 5;
    }
    // Unreachable for a valid Task (its status is always one of the above), but
    // kept so an out-of-range enum value is rejected rather than stored blindly.
    throw StorageError("unknown TaskStatus");
}

// Reverse of statusToInteger: decodes a stored INTEGER back into TaskStatus.
// Any value outside the known mapping is rejected (never silently mapped to
// Pending), so a corrupt status column surfaces as StorageError.
adr::core::TaskStatus statusFromInteger(std::int64_t value)
{
    switch (value) {
        case 0: return adr::core::TaskStatus::Pending;
        case 1: return adr::core::TaskStatus::InProgress;
        case 2: return adr::core::TaskStatus::Blocked;
        case 3: return adr::core::TaskStatus::Completed;
        case 4: return adr::core::TaskStatus::Failed;
        case 5: return adr::core::TaskStatus::Cancelled;
        default: throw StorageError("unknown status value in database");
    }
}

// Converts a time_point to signed Unix epoch nanoseconds for storage as an
// int64. The conversion is exact only: sub-nanosecond precision and results
// outside the int64 range are rejected with StorageError.
//
//   nanoseconds = count * Num * 1'000'000'000 / Den,   native period = ratio<Num,Den>
//
// Only 64-bit integer types are used. The denominator is cancelled against each
// numerator factor with std::gcd before any multiplication, and every
// multiplication is range-checked, so nothing overflows. The sign is handled
// separately so INT64_MIN is treated correctly.
std::int64_t toNanos(adr::core::Task::TimePoint tp)
{
    using Native = adr::core::Task::Clock::duration;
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

    // Magnitude of count in unsigned space. The two's-complement form avoids
    // negating INT64_MIN directly.
    const std::uint64_t magCount = (count < 0)
        ? (static_cast<std::uint64_t>(~static_cast<std::uint64_t>(count)) + 1u)
        : static_cast<std::uint64_t>(count);

    const std::uint64_t num = static_cast<std::uint64_t>(Native::period::num);
    const std::uint64_t den = static_cast<std::uint64_t>(Native::period::den);

    // Cancel the denominator against each numerator factor before multiplying,
    // so the multipliers stay small and no intermediate can overflow.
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

    // Exactness: a whole number of nanoseconds requires the denominator to fully
    // cancel. Any leftover denominator means sub-nanosecond precision.
    if (d != 1) {
        throw StorageError(
            "timestamp carries precision finer than one nanosecond");
    }

    // Multiply the remaining factors, rejecting any product past 2^63. Because
    // b and c are >= 1, the partial products are non-decreasing, so checking
    // each step against kMaxMag neither misses nor falsely reports overflow.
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
        throw StorageError(
            "timestamp is out of the representable nanosecond range");
    }

    // Apply the sign. mag is in [0, 2^63]; only -2^63 fits in int64.
    if (count >= 0) {
        if (mag > kMaxMag - 1) {
            throw StorageError(
                "timestamp is out of the representable nanosecond range");
        }
        return static_cast<std::int64_t>(mag);
    }
    if (mag == kMaxMag) {
        return std::numeric_limits<std::int64_t>::min();
    }
    return -static_cast<std::int64_t>(mag);
}

// Reverse of toNanos: converts a stored Unix epoch nanosecond count (int64)
// back into a native clock time_point. The conversion is exact only — values
// that are not a whole number of native ticks, or whose native count does not
// fit the clock's rep, are rejected with StorageError. It mirrors toNanos: the
// denominator (Num * 1e9) is cancelled against the numerator factors
// (|nanos|, Den) with std::gcd before any multiplication, every multiplication
// is range-checked, and the sign is handled separately so INT64_MIN works.
//
//   count = nanos * Den / (Num * 1'000'000'000),   native period = ratio<Num,Den>
adr::core::Task::TimePoint fromNanos(std::int64_t nanos)
{
    using Native = adr::core::Task::Clock::duration;
    using Rep = Native::rep;

    static_assert(std::is_integral_v<Rep>, "clock duration rep must be integral");
    static_assert(std::is_signed_v<Rep>, "clock duration rep must be signed");
    static_assert(sizeof(Rep) <= sizeof(std::int64_t),
                  "clock duration rep must not exceed 64 bits");
    static_assert(sizeof(std::intmax_t) <= sizeof(std::int64_t),
                  "std::ratio width not supported");

    constexpr std::uint64_t kNanosPerSec = 1'000'000'000ULL;

    // Denominator factors: Num and 1e9. Numerator factors: |nanos| and Den.
    // Splitting avoids overflowing int64 when building either side up front.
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
    // Cancel each denominator factor against each numerator factor. If the
    // stored value is an exact number of native ticks, both denominators reach 1.
    cancel(denA, numA);
    cancel(denA, numB);
    cancel(denB, numA);
    cancel(denB, numB);

    if (denA != 1 || denB != 1) {
        throw StorageError(
            "timestamp carries precision finer than the native clock allows");
    }

    // Largest magnitude that fits in Rep (2^digits, the magnitude of Rep::min).
    // digits is the count of significant bits excluding the sign bit, which
    // states the algorithm's bit-width assumption precisely (no byte=8/padding
    // assumption).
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
        throw StorageError(
            "timestamp is out of the representable native range");
    }

    // Apply the sign. Only -2^(bits-1) (Rep::min) needs the exact magnitude.
    if (nanos < 0) {
        if (mag == kMaxMag) {
            return adr::core::Task::TimePoint{Native{
                std::numeric_limits<Rep>::min()}};
        }
        return adr::core::Task::TimePoint{
            Native{-static_cast<Rep>(mag)}};
    }
    if (mag > kMaxMag - 1) {
        throw StorageError(
            "timestamp is out of the representable native range");
    }
    return adr::core::Task::TimePoint{Native{static_cast<Rep>(mag)}};
}

} // namespace

// ---- PImpl: полное определение реализации и удержание sqlite3* ----------
// Всё, что зависит от SQLite, живёт здесь. Заголовок видит только неполный
// тип Impl.
struct SQLiteTaskRepository::Impl {
    // Only SQLiteTaskRepository talks to this implementation detail.
    friend class adr::repo::SQLiteTaskRepository;

    // RAII-владение соединением: deleter вызывает sqlite3_close_v2.
    std::unique_ptr<sqlite3, decltype(&closeConnection)> conn{nullptr, closeConnection};

    Impl(std::filesystem::path db_path)
    {
        const std::string path = db_path.string();

        sqlite3* raw = nullptr;
        const int rc = sqlite3_open_v2(
            path.c_str(), &raw,
            SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
        if (rc != SQLITE_OK) {
            // Копируем сообщение ДО закрытия — иначе use-after-close.
            const std::string err = lastError(raw);
            closeConnection(raw);
            throw StorageError(
                "failed to open database '" + path + "': " + err);
        }
        conn.reset(raw);

        // Sets the busy timeout. The function returns a result code, so we
        // check it for SQLITE_OK and throw StorageError on failure.
        const int busy_rc = sqlite3_busy_timeout(conn.get(), 5000);
        if (busy_rc != SQLITE_OK) {
            throw StorageError("cannot set busy timeout: " + lastError(conn.get()));
        }

        const long long version = readSchemaVersion();
        if (version == 0) {
            initSchemaV1();
        } else if (version == 1) {
            // Существующая согласованная схема принята.
        } else {
            throw StorageError(
                "unsupported database schema version: " + std::to_string(version));
        }
    }

    // Деструктор генерируется автоматически и закрывает соединение через
    // deleter unique_ptr. Копирование запрещено.
    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;

private:
    // Читает PRAGMA user_version. SQLITE_ROW — единственный допустимый
    // результат sqlite3_step; SQLITE_DONE считается ошибкой. Сообщение SQLite
    // сохраняется до finalize (finalize может очистить состояние ошибки),
    // statement финализируется при любом исходе, проверяется результат finalize.
    long long readSchemaVersion()
    {
        sqlite3_stmt* stmt = nullptr;
        const int prc = sqlite3_prepare_v2(
            conn.get(), "PRAGMA user_version;", -1, &stmt, nullptr);
        if (prc != SQLITE_OK) {
            // Capture the message BEFORE finalize: sqlite3_finalize can change
            // the connection's error state, otherwise we'd report the wrong cause.
            const std::string err = lastError(conn.get());
            // При ошибке prepare stmt обычно nullptr, но освобождаем его, если он
            // не nullptr, чтобы гарантировать финализацию при любом исходе.
            if (stmt != nullptr) {
                sqlite3_finalize(stmt);
            }
            throw StorageError("cannot read schema version: " + err);
        }

        const int step_rc = sqlite3_step(stmt);
        if (step_rc != SQLITE_ROW) {
            // SQLITE_DONE (или любое другое значение) — ошибка: PRAGMA
            // user_version всегда возвращает ровно одну строку.
            const std::string err = lastError(conn.get());  // до finalize.
            sqlite3_finalize(stmt);
            throw StorageError("cannot read schema version: " + err);
        }

        const long long version = sqlite3_column_int64(stmt, 0);

        const int fin_rc = sqlite3_finalize(stmt);
        if (fin_rc != SQLITE_OK) {
            throw StorageError(
                "cannot finalize schema version query: " + lastError(conn.get()));
        }
        return version;
    }

    void initSchemaV1()
    {
        const char* createTable =
            "CREATE TABLE tasks ("
            "  id TEXT PRIMARY KEY NOT NULL,"
            "  description TEXT NOT NULL,"
            "  status INTEGER NOT NULL,"
            "  created_at INTEGER NOT NULL,"
            "  modified_at INTEGER NOT NULL"
            ");";

        int rc = sqlite3_exec(conn.get(), "BEGIN;", nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            throw StorageError("cannot begin schema migration: " + lastError(conn.get()));
        }

        rc = sqlite3_exec(conn.get(), createTable, nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            const std::string original = lastError(conn.get());
            rollback();
            throw StorageError("cannot create table tasks: " + original);
        }

        rc = sqlite3_exec(conn.get(), "PRAGMA user_version = 1;", nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            const std::string original = lastError(conn.get());
            rollback();
            throw StorageError("cannot set schema version: " + original);
        }

        // COMMIT — последним. Если он упадёт, сохраняем первоначальную ошибку
        // и не даём ошибке отката её замаскировать.
        rc = sqlite3_exec(conn.get(), "COMMIT;", nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            const std::string original = lastError(conn.get());
            rollback();
            throw StorageError("cannot commit schema migration: " + original);
        }
    }

    void rollback() noexcept
    {
        // Best-effort: соединение всё равно будет закрыто, а первоначальная
        // ошибка (если есть) сообщается вызывающей стороной, а не здесь.
        sqlite3_exec(conn.get(), "ROLLBACK;", nullptr, nullptr, nullptr);
    }

    // Binds a std::string as text using its exact byte length. Passing the
    // real length (not -1) preserves embedded null bytes instead of truncating
    // at the first one; SQLITE_TRANSIENT makes SQLite copy the bytes. The
    // length must fit the API's int length parameter.
    void bindText(sqlite3_stmt* stmt, int col, const std::string& value)
    {
        const std::size_t len = value.size();
        if (len > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            throw StorageError("value is too long to bind to SQLite");
        }
        const int rc = sqlite3_bind_text(
            stmt, col, value.data(), static_cast<int>(len), SQLITE_TRANSIENT);
        if (rc != SQLITE_OK) {
            throw StorageError("cannot bind text: " + lastError(conn.get()));
        }
    }

    // Atomic upsert by Task::id(). INSERT ... ON CONFLICT(id) DO UPDATE
    // replaces the whole row for a matching id (full-replace upsert): all
    // fields are overwritten with the passed state. Timestamps are not
    // generated or corrected; the source Task is never modified.
    //
    // Status + timestamp conversions are computed BEFORE prepare so a bad
    // value throws cleanly, with no prepared statement or open transaction
    // side effects. All statements are finalized (RAII guard) and SQLite
    // errors are mapped to StorageError.
    void save(const adr::core::Task& task)
    {
        const std::int64_t statusInt = statusToInteger(task.status());
        const std::int64_t createdNanos = toNanos(task.createdAt());
        const std::int64_t modifiedNanos = toNanos(task.modifiedAt());

        constexpr const char* kUpsertSql =
            "INSERT INTO tasks (id, description, status, created_at, modified_at)"
            " VALUES (?, ?, ?, ?, ?)"
            " ON CONFLICT(id) DO UPDATE SET"
            "   description = excluded.description,"
            "   status = excluded.status,"
            "   created_at = excluded.created_at,"
            "   modified_at = excluded.modified_at";

        sqlite3_stmt* stmt = nullptr;
        const int prc = sqlite3_prepare_v2(
            conn.get(), kUpsertSql, -1, &stmt, nullptr);
        if (prc != SQLITE_OK) {
            // Message BEFORE finalize: sqlite3_finalize changes error state.
            const std::string err = lastError(conn.get());
            if (stmt != nullptr) { sqlite3_finalize(stmt); }
            throw StorageError("cannot prepare save: " + err);
        }
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> guard{
            stmt, sqlite3_finalize};

        const std::string& id = task.id();
        const std::string& description = task.description();
        bindText(stmt, 1, id);
        bindText(stmt, 2, description);
        const int b3 = sqlite3_bind_int64(stmt, 3, statusInt);
        if (b3 != SQLITE_OK) {
            throw StorageError("cannot bind status: " + lastError(conn.get()));
        }
        const int b4 = sqlite3_bind_int64(stmt, 4, createdNanos);
        if (b4 != SQLITE_OK) {
            throw StorageError(
                "cannot bind created_at: " + lastError(conn.get()));
        }
        const int b5 = sqlite3_bind_int64(stmt, 5, modifiedNanos);
        if (b5 != SQLITE_OK) {
            throw StorageError(
                "cannot bind modified_at: " + lastError(conn.get()));
        }

        const int rc = sqlite3_step(stmt);
        if (rc != SQLITE_DONE) {
            const std::string err = lastError(conn.get());
            throw StorageError("cannot save task: " + err);
        }
    }

    // Reads a single task by id. Returns std::nullopt when no row matches; that
    // is not an error. Every SQLite failure and every malformed row (wrong
    // column types, unknown status, unrepresentable timestamp) is reported as
    // StorageError, and reconstitute's domain errors are folded into it too.
    std::optional<adr::core::Task> get(const std::string& id)
    {
        constexpr const char* kSelectSql =
            "SELECT id, description, status, created_at, modified_at "
            "FROM tasks WHERE id = ?";

        sqlite3_stmt* stmt = nullptr;
        const int prc = sqlite3_prepare_v2(
            conn.get(), kSelectSql, -1, &stmt, nullptr);
        if (prc != SQLITE_OK) {
            // Message BEFORE finalize: sqlite3_finalize changes error state.
            const std::string err = lastError(conn.get());
            if (stmt != nullptr) { sqlite3_finalize(stmt); }
            throw StorageError("cannot prepare get: " + err);
        }
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> guard{
            stmt, sqlite3_finalize};

        bindText(stmt, 1, id);

        const int step = sqlite3_step(stmt);
        if (step == SQLITE_DONE) {
            return std::nullopt;   // no row with this id
        }
        if (step != SQLITE_ROW) {
            throw StorageError("cannot read task: " + lastError(conn.get()));
        }

        // Verify the stored column types explicitly so a malformed row is never
        // silently reinterpreted through sqlite3_column_int64().
        if (sqlite3_column_type(stmt, 0) != SQLITE_TEXT ||
            sqlite3_column_type(stmt, 1) != SQLITE_TEXT) {
            throw StorageError("unexpected text type in id/description column");
        }
        if (sqlite3_column_type(stmt, 2) != SQLITE_INTEGER ||
            sqlite3_column_type(stmt, 3) != SQLITE_INTEGER ||
            sqlite3_column_type(stmt, 4) != SQLITE_INTEGER) {
            throw StorageError("unexpected integer type in status/timestamp column");
        }

        // Get the text pointers first and validate them: sqlite3_column_text()
        // may return nullptr on an allocation failure, and passing that to
        // std::string is undefined even for a zero-length value. Reading text
        // before bytes also follows SQLite's recommended access order. The
        // diagnostic is captured BEFORE the RAII guard finalizes the statement,
        // since finalize can overwrite the connection's error state.
        const char* idPtr =
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        const char* descPtr =
            reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        if (idPtr == nullptr || descPtr == nullptr) {
            throw StorageError("cannot read text column: " + lastError(conn.get()));
        }
        // Read text by explicit byte count so embedded NULs survive intact.
        const int idBytes = sqlite3_column_bytes(stmt, 0);
        const int descBytes = sqlite3_column_bytes(stmt, 1);
        const std::string idValue{idPtr, static_cast<std::size_t>(idBytes)};
        const std::string descValue{
            descPtr, static_cast<std::size_t>(descBytes)};

        const std::int64_t statusInt = sqlite3_column_int64(stmt, 2);
        const std::int64_t createdNanos = sqlite3_column_int64(stmt, 3);
        const std::int64_t modifiedNanos = sqlite3_column_int64(stmt, 4);

        try {
            return adr::core::Task::reconstitute(
                idValue, descValue, statusFromInteger(statusInt),
                fromNanos(createdNanos), fromNanos(modifiedNanos));
        } catch (const std::invalid_argument& e) {
            // Domain invariant violation (empty id/description, modifiedAt <
            // createdAt, unknown status): surface it as a storage error.
            throw StorageError(std::string("invalid stored task: ") + e.what());
        }
    }

    // Removes a task by id. Returns true only if a row with that id actually
    // existed and was deleted; false if no row matched. A missing row is not an
    // error, so repeated removal is safely idempotent. sqlite3_changes() counts
    // rows the preceding DELETE affected; on this single-connection,
    // single-threaded design that is a reliable count of deleted rows. SQLite
    // failures are mapped to StorageError and the statement is finalized
    // (RAII guard) on every path.
    bool remove(const std::string& id)
    {
        constexpr const char* kDeleteSql = "DELETE FROM tasks WHERE id = ?";

        sqlite3_stmt* stmt = nullptr;
        const int prc = sqlite3_prepare_v2(
            conn.get(), kDeleteSql, -1, &stmt, nullptr);
        if (prc != SQLITE_OK) {
            // Message BEFORE finalize: sqlite3_finalize changes error state.
            const std::string err = lastError(conn.get());
            if (stmt != nullptr) { sqlite3_finalize(stmt); }
            throw StorageError("cannot prepare remove: " + err);
        }
        std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)> guard{
            stmt, sqlite3_finalize};

        bindText(stmt, 1, id);

        const int rc = sqlite3_step(stmt);
        if (rc != SQLITE_DONE) {
            const std::string err = lastError(conn.get());
            throw StorageError("cannot remove task: " + err);
        }

        const int changes = sqlite3_changes(conn.get());
        return changes > 0;
    }
};

// ---- Внешний класс ------------------------------------------------------

SQLiteTaskRepository::SQLiteTaskRepository(std::filesystem::path db_path)
    : impl_(std::make_unique<Impl>(std::move(db_path)))
{
    // Если Impl бросает (ошибка открытия/схемы), impl_ не инициализируется,
    // поэтому утечений нет — соединение уже закрыто внутри конструкторa Impl.
}

// Определяется в .cpp, где Impl уже полный: это необходимо, чтобы
// unique_ptr<Impl> мог корректно вызовить деструктор Impl.
SQLiteTaskRepository::~SQLiteTaskRepository() = default;

void SQLiteTaskRepository::save(const adr::core::Task& task)
{
    impl_->save(task);
}

std::optional<adr::core::Task>
SQLiteTaskRepository::get(const std::string& id) const
{
    return impl_->get(id);
}

bool SQLiteTaskRepository::remove(const std::string& id)
{
    return impl_->remove(id);
}

} // namespace adr::repo
