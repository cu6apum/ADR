// Контрактные тесты Result Store (ADR-CONTRACT-005 §10; дизайн Rev 3 §9).
// Ожидаемое поведение выводится из контракта и дизайна, а не из реализации.
//
// Покрытие: round-trip всех трёх исходов; strict kind↔text validation
// (Owner decision UQ-1 / Reading A); несколько результатов на Task; пустой
// набор; независимый retrieval по reference; канонические и неканонические
// references (включая переполнение); инвариант ReferenceLookup на значениях,
// возвращённых компонентом; независимость возвращаемых копий; immutability;
// целостность ассоциации; невалидные Task id до персистентации; отказы
// конструирования/открытия; валидация существующей схемы (включая UNIQUE-
// индекс и inline UNIQUE constraint); инъекция триггера отказа записи
// (RAISE(ABORT)) с сохранностью baseline и успешным повтором после удаления
// триггера; точные controlled-clock timestamps (fixed и stepping); restart
// durability через настоящую границу процесса (дочерний процесс).
//
// Базы хранятся во временных каталогах и гарантированно удаляются (RAII),
// поэтому имена не статические и не сталкиваются между runs.

#include "result_store.hpp"
#include "result_store_test_support.hpp"

#include <sqlite3.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

using adr::result::Outcome;
using adr::result::ReferenceLookup;
using adr::result::ResultInput;
using adr::result::ResultReference;
using adr::result::ResultStore;
using adr::result::ResultStoreError;
using adr::result::StoredResult;

namespace {

// ---------------------------------------------------------------------------
// Временная база: уникальный каталог через mkdtemp, удаляется при выходе.
// ---------------------------------------------------------------------------

class TempDb {
public:
    explicit TempDb(std::string tag)
    {
        const std::string template_path = fs::temp_directory_path().string() +
            "/adr_result_test_" + std::to_string(::getpid()) + "_" + tag +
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

// ---------------------------------------------------------------------------
// Тестовые хелперы SQLite (инфраструктура теста, не API компонента).
// ---------------------------------------------------------------------------

// Открывает (при необходимости создавая) БД напрямую и применяет SQL —
// только для подготовки состояния, которое компонент сам создать не может:
// повреждённые/модифицированные схемы, инъекции триггера.
void runRawSql(const fs::path& db, const char* sql, bool create = false)
{
    sqlite3* raw = nullptr;
    const int open_rc = sqlite3_open_v2(
        db.c_str(), &raw,
        create ? (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE)
               : SQLITE_OPEN_READWRITE,
        nullptr);
    // SQLite может выделить sqlite3* даже при ошибке открытия — указатель
    // сразу под RAII, до проверки результата.
    std::unique_ptr<sqlite3, decltype(&sqlite3_close)> guard{
        raw, &sqlite3_close};
    if (open_rc != SQLITE_OK) {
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

std::string readFileBytes(const fs::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("cannot read file: " + path.string());
    }
    return std::string(std::istreambuf_iterator<char>(in),
                       std::istreambuf_iterator<char>());
}

// ---------------------------------------------------------------------------
// Controlled clocks (дизайн §4.4; C5 §6.5). Состояние — file-scope static
// тестового TU; фабрика makeResultStoreForTest принимает function pointer.
// ---------------------------------------------------------------------------

using Clock = std::chrono::system_clock;

const Clock::time_point kFixedTime =
    Clock::time_point{std::chrono::seconds(1'700'000'000)};

Clock::time_point fixedClockNow()
{
    return kFixedTime;
}

// Stepping clock с явным сбросом: тест управляет счётчиком напрямую
// (g_stepCounter = 0 перед использованием).
int g_stepCounter = 0;

Clock::time_point controlledSteppingNow()
{
    return Clock::time_point{std::chrono::seconds(1'700'000'000 + g_stepCounter++)};
}

// ---------------------------------------------------------------------------
// Хелперы записи и сравнения.
// ---------------------------------------------------------------------------

ResultInput makeSucceeded(const std::string& taskId, const std::string& text)
{
    ResultInput in;
    in.task_id = taskId;
    in.outcome = Outcome::Succeeded;
    in.response_text = text;
    return in;
}

ResultInput makeProviderError(const std::string& taskId,
                              const std::string* detail)
{
    ResultInput in;
    in.task_id = taskId;
    in.outcome = Outcome::ProviderError;
    if (detail != nullptr) {
        in.response_text = *detail;
    }
    return in;
}

ResultInput makeProviderUnavailable(const std::string& taskId)
{
    ResultInput in;
    in.task_id = taskId;
    in.outcome = Outcome::ProviderUnavailable;
    return in;
}

bool sameContent(const StoredResult& a, const StoredResult& b)
{
    return a.reference == b.reference && a.task_id == b.task_id &&
        a.outcome == b.outcome && a.response_text == b.response_text &&
        a.provider_identity == b.provider_identity &&
        a.created_at == b.created_at;
}

// Сравнение множеств по reference (порядок выдачи — факт реализации, не
// гарантия контракта; дизайн §9.2: set-equality, не order).
std::set<ResultReference> referencesOf(const std::vector<StoredResult>& v)
{
    std::set<ResultReference> refs;
    for (const StoredResult& r : v) {
        refs.insert(r.reference);
    }
    return refs;
}

// ---------------------------------------------------------------------------
// Дочерний процесс для теста перезапуска (дизайн §9.3): настоящая граница
// процесса — запись выполняется в дочернем процессе, чтение в родительском.
// ---------------------------------------------------------------------------

int childStoreMode(int argc, char** argv)
{
    // --child-store <db> <task_id> <response_text> <reffile>
    if (argc != 6) {
        std::fprintf(stderr, "child-store: expected 5 arguments\n");
        return 2;
    }
    try {
        ResultStore store(argv[2]);
        ResultInput in = makeSucceeded(argv[3], argv[4]);
        in.provider_identity = "child-provider";
        const ResultReference ref = store.store(in);
        std::ofstream out(argv[5], std::ios::trunc);
        if (!out) {
            return 3;
        }
        out << ref;
        return 0;
    } catch (...) {
        return 1;
    }
}

} // namespace

// ===========================================================================
// Тесты
// ===========================================================================

// --- Round trip всех трёх исходов + точные controlled-clock timestamps -----

void test_round_trip_all_outcomes()
{
    TempDb td("roundtrip");
    auto store = adr::result::makeResultStoreForTest(td.db().string(), fixedClockNow);

    // Succeeded: текст присутствует (Reading A).
    ResultInput s = makeSucceeded("task-rt", "response body");
    s.provider_identity = "strata";
    const ResultReference refS = store->store(s);

    // ProviderError с детализацией и без — оба допустимы (C5 §3.2).
    const std::string detail = "provider said no";
    ResultInput pe = makeProviderError("task-rt", &detail);
    pe.provider_identity = "strata";
    const ResultReference refPe = store->store(pe);

    ResultInput peNoDetail = makeProviderError("task-rt", nullptr);
    const ResultReference refPeNo = store->store(peNoDetail);

    // ProviderUnavailable: текст отсутствует (Reading A).
    ResultInput pu = makeProviderUnavailable("task-rt");
    const ResultReference refPu = store->store(pu);

    check("roundtrip: references are non-empty",
          !refS.empty() && !refPe.empty() && !refPeNo.empty() && !refPu.empty());

    // Succeeded round trip — все поля, точный timestamp (fixed clock).
    ReferenceLookup ls = store->getByReference(refS);
    bool okS = ls.kind == ReferenceLookup::Kind::Found && ls.result.has_value();
    if (okS) {
        const StoredResult& r = *ls.result;
        okS = r.reference == refS && r.task_id == "task-rt" &&
            r.outcome == Outcome::Succeeded &&
            r.response_text.has_value() && *r.response_text == "response body" &&
            r.provider_identity.has_value() && *r.provider_identity == "strata" &&
            r.created_at == kFixedTime;
    }
    check("roundtrip: Succeeded record intact (exact controlled timestamp)", okS);

    // ProviderError с детализацией.
    ReferenceLookup lpe = store->getByReference(refPe);
    bool okPe = lpe.kind == ReferenceLookup::Kind::Found && lpe.result.has_value();
    if (okPe) {
        const StoredResult& r = *lpe.result;
        okPe = r.outcome == Outcome::ProviderError &&
            r.response_text.has_value() && *r.response_text == detail &&
            r.provider_identity.has_value() && *r.provider_identity == "strata" &&
            r.created_at == kFixedTime;
    }
    check("roundtrip: ProviderError with detail intact", okPe);

    // ProviderError без детализации.
    ReferenceLookup lpeNo = store->getByReference(refPeNo);
    bool okPeNo = lpeNo.kind == ReferenceLookup::Kind::Found &&
        lpeNo.result.has_value();
    if (okPeNo) {
        const StoredResult& r = *lpeNo.result;
        okPeNo = r.outcome == Outcome::ProviderError && !r.response_text.has_value() &&
            !r.provider_identity.has_value();
    }
    check("roundtrip: ProviderError without detail intact", okPeNo);

    // ProviderUnavailable: текст и идентичность отсутствуют.
    ReferenceLookup lpu = store->getByReference(refPu);
    bool okPu = lpu.kind == ReferenceLookup::Kind::Found && lpu.result.has_value();
    if (okPu) {
        const StoredResult& r = *lpu.result;
        okPu = r.outcome == Outcome::ProviderUnavailable &&
            !r.response_text.has_value() && !r.provider_identity.has_value();
    }
    check("roundtrip: ProviderUnavailable intact (no text, no identity)", okPu);

    // Все четыре reference различны (уникальность).
    check("roundtrip: references unique",
          refS != refPe && refS != refPeNo && refS != refPu &&
          refPe != refPeNo && refPe != refPu && refPeNo != refPu);
}

// --- Controlled clock: fixed и stepping ------------------------------------

void test_controlled_clock_fixed()
{
    TempDb td("fixedclock");
    auto store = adr::result::makeResultStoreForTest(td.db().string(), fixedClockNow);

    const ResultReference r1 = store->store(makeSucceeded("t-fixed", "a"));
    const ResultReference r2 = store->store(makeSucceeded("t-fixed", "b"));

    bool ok = true;
    for (const ResultReference* ref : {&r1, &r2}) {
        ReferenceLookup l = store->getByReference(*ref);
        ok = ok && l.kind == ReferenceLookup::Kind::Found &&
            l.result.has_value() && l.result->created_at == kFixedTime;
    }
    check("controlled clock (fixed): exact created_at on every record", ok);
}

void test_controlled_clock_stepping()
{
    TempDb td("stepclock");
    g_stepCounter = 0;
    auto store = adr::result::makeResultStoreForTest(
        td.db().string(), controlledSteppingNow);

    const ResultReference r1 = store->store(makeSucceeded("t-step", "a"));
    const ResultReference r2 = store->store(makeSucceeded("t-step", "b"));
    const ResultReference r3 = store->store(makeSucceeded("t-step", "c"));

    const Clock::time_point t1 = Clock::time_point{std::chrono::seconds(1'700'000'000)};
    const Clock::time_point t2 = Clock::time_point{std::chrono::seconds(1'700'000'001)};
    const Clock::time_point t3 = Clock::time_point{std::chrono::seconds(1'700'000'002)};

    bool ok = true;
    const std::pair<ResultReference, Clock::time_point> expected[] = {
        {r1, t1}, {r2, t2}, {r3, t3}};
    for (const auto& [ref, ts] : expected) {
        ReferenceLookup l = store->getByReference(ref);
        ok = ok && l.kind == ReferenceLookup::Kind::Found &&
            l.result.has_value() && l.result->created_at == ts;
    }
    check("controlled clock (stepping): exact increasing timestamps", ok);
}

// --- Production clock: bounded window ---------------------------------------

void test_production_clock_window()
{
    TempDb td("prodclock");
    const Clock::time_point before = Clock::now();
    {
        ResultStore store(td.db().string());
        const ResultReference ref = store.store(makeSucceeded("t-prod", "x"));
        ReferenceLookup l = store.getByReference(ref);
        const Clock::time_point after = Clock::now();
        bool ok = l.kind == ReferenceLookup::Kind::Found && l.result.has_value() &&
            l.result->created_at >= before && l.result->created_at <= after;
        check("production clock: created_at within bounded window", ok);
    }
}

// --- Несколько результатов на Task; пустой набор -----------------------------

void test_multiple_results_per_task()
{
    TempDb td("multi");
    ResultStore store(td.db().string());

    const ResultReference r1 = store.store(makeSucceeded("task-multi", "one"));
    const ResultReference r2 = store.store(makeProviderUnavailable("task-multi"));
    const ResultReference r3 = store.store(makeSucceeded("task-multi", "three"));

    const std::vector<StoredResult> results = store.getByTaskId("task-multi");
    check("multiple results per Task: exactly N returned", results.size() == 3);

    // Set-equality по reference (порядок — не гарантия контракта).
    const std::set<ResultReference> expected = {r1, r2, r3};
    check("multiple results per Task: set-equal to stored references",
          referencesOf(results) == expected);

    // Пустой набор — нормальный исход.
    const std::vector<StoredResult> empty = store.getByTaskId("no-such-task");
    check("empty Task result set: normal empty vector", empty.empty());
}

// --- Независимый retrieval по reference --------------------------------------

void test_retrieval_independence()
{
    TempDb td("indep");
    ResultStore store(td.db().string());

    const ResultReference r1 = store.store(makeSucceeded("task-indep", "first"));
    store.store(makeSucceeded("task-indep", "second"));

    // Один результат по reference — без загрузки остальных.
    ReferenceLookup l = store.getByReference(r1);
    bool ok = l.kind == ReferenceLookup::Kind::Found && l.result.has_value() &&
        l.result->reference == r1 &&
        l.result->response_text.has_value() && *l.result->response_text == "first";
    check("retrieval independence: single result by reference only", ok);
}

// --- Immutability и целостность ассоциации -----------------------------------

void test_immutability_and_association()
{
    TempDb td("immut");
    ResultStore store(td.db().string());

    ResultInput in = makeSucceeded("task-immut", "original");
    in.provider_identity = "prov";
    const ResultReference ref = store.store(in);

    // Дальнейшие записи/чтения не меняют первую запись.
    store.store(makeSucceeded("task-immut", "later"));
    store.getByTaskId("task-immut");

    ReferenceLookup l = store.getByReference(ref);
    bool ok = l.kind == ReferenceLookup::Kind::Found && l.result.has_value();
    if (ok) {
        const StoredResult& r = *l.result;
        ok = r.reference == ref && r.task_id == "task-immut" &&
            r.outcome == Outcome::Succeeded &&
            r.response_text.has_value() && *r.response_text == "original" &&
            r.provider_identity.has_value() && *r.provider_identity == "prov";
    }
    check("immutability: first record unchanged after further operations", ok);

    // Ассоциация фиксирована при персистентации.
    const std::vector<StoredResult> all = store.getByTaskId("task-immut");
    bool assocOk = all.size() == 2;
    for (const StoredResult& r : all) {
        assocOk = assocOk && r.task_id == "task-immut";
    }
    check("association integrity: task_id fixed at persistence", assocOk);
}

// --- Возвращаемые копии независимы ---------------------------------------------

void test_returned_copy_independence()
{
    TempDb td("copies");
    ResultStore store(td.db().string());

    const ResultReference ref = store.store(makeSucceeded("task-copy", "stored text"));

    ReferenceLookup l = store.getByReference(ref);
    bool ok = l.kind == ReferenceLookup::Kind::Found && l.result.has_value();
    if (ok) {
        // Мутация возвращённой копии.
        l.result->response_text = "mutated";
        l.result->task_id = "mutated-task";
    }

    // Хранимое состояние не изменилось.
    ReferenceLookup l2 = store.getByReference(ref);
    ok = ok && l2.kind == ReferenceLookup::Kind::Found && l2.result.has_value() &&
        l2.result->response_text.has_value() && *l2.result->response_text == "stored text" &&
        l2.result->task_id == "task-copy";

    // Копии из getByTaskId тоже независимы.
    std::vector<StoredResult> v = store.getByTaskId("task-copy");
    if (!v.empty()) {
        v[0].response_text = "mutated again";
    }
    ReferenceLookup l3 = store.getByReference(ref);
    ok = ok && l3.result.has_value() && l3.result->response_text.has_value() &&
        *l3.result->response_text == "stored text";

    check("returned copies: mutation does not affect stored state", ok);
}

// --- Инвариант ReferenceLookup на значениях компонента --------------------------

void test_reference_lookup_invariant()
{
    TempDb td("lookupinv");
    ResultStore store(td.db().string());

    const ResultReference ref = store.store(makeSucceeded("task-inv", "x"));

    bool ok = true;
    // Found ⇒ payload present.
    ReferenceLookup found = store.getByReference(ref);
    ok = ok && (found.kind != ReferenceLookup::Kind::Found || found.result.has_value());
    ok = ok && (found.kind == ReferenceLookup::Kind::Found) == found.result.has_value();

    // NotFound ⇒ payload absent (неизвестный и неканонический references).
    for (const char* bad : {"999999", "0", "007", "-1", "+1", "", "  ", "abc",
                            "9223372036854775808"}) {
        ReferenceLookup nf = store.getByReference(bad);
        ok = ok && (nf.kind != ReferenceLookup::Kind::Found || nf.result.has_value());
        ok = ok && (nf.kind == ReferenceLookup::Kind::Found) == nf.result.has_value();
    }
    check("ReferenceLookup invariant holds on component-returned values", ok);
}

// --- Канонический парсинг references --------------------------------------------

void test_reference_canonical_parsing()
{
    TempDb td("parse");
    ResultStore store(td.db().string());

    const ResultReference ref = store.store(makeSucceeded("task-parse", "x"));

    // Канонический reference существующей строки → Found.
    bool ok = store.getByReference(ref).kind == ReferenceLookup::Kind::Found;

    // Канонический reference несуществующей строки → NotFound.
    ok = ok && store.getByReference("999999").kind == ReferenceLookup::Kind::NotFound;

    // Неканонические формы → NotFound (никогда не ошибка).
    const char* nonCanonical[] = {
        "007",                      // ведущие нули
        "0",                        // ноль
        "-7", "+7",                 // знак
        "",                         // пусто
        "   ",                      // только пробелы
        "12a", "a12", "1.5", "1 2", // не-цифровые символы / пробелы
        "9223372036854775808",      // INT64_MAX + 1 (переполнение)
        "99999999999999999999",     // далеко за int64
    };
    for (const char* bad : nonCanonical) {
        ReferenceLookup l = store.getByReference(bad);
        ok = ok && l.kind == ReferenceLookup::Kind::NotFound && !l.result.has_value();
    }
    check("canonical reference parsing: non-canonical forms are NotFound", ok);
}

// --- Strict kind↔text validation (Owner decision UQ-1 / Reading A) --------------

void test_kind_text_correspondence()
{
    TempDb td("kindtext");
    ResultStore store(td.db().string());

    // Succeeded без текста → invalid_argument, до персистентации.
    bool threwSucceeded = false;
    try {
        ResultInput bad;
        bad.task_id = "task-kt";
        bad.outcome = Outcome::Succeeded;   // response_text отсутствует
        store.store(bad);
    } catch (const std::invalid_argument&) {
        threwSucceeded = true;
    }
    check("Reading A: Succeeded without text rejected (invalid_argument)", threwSucceeded);

    // ProviderUnavailable с текстом → invalid_argument.
    bool threwUnavailable = false;
    try {
        ResultInput bad;
        bad.task_id = "task-kt";
        bad.outcome = Outcome::ProviderUnavailable;
        bad.response_text = "should not be here";
        store.store(bad);
    } catch (const std::invalid_argument&) {
        threwUnavailable = true;
    }
    check("Reading A: ProviderUnavailable with text rejected (invalid_argument)", threwUnavailable);

    // Ни одна невалидная запись не персистирована: набор по task-kt пуст.
    check("Reading A: rejected records left nothing persisted",
          store.getByTaskId("task-kt").empty());

    // ProviderError допускает оба варианта.
    const std::string peDetail = "detail";
    bool peOk = true;
    try {
        store.store(makeProviderError("task-kt", nullptr));
        store.store(makeProviderError("task-kt", &peDetail));
    } catch (...) {
        peOk = false;
    }
    check("Reading A: ProviderError accepts text present and absent", peOk &&
          store.getByTaskId("task-kt").size() == 2);

    // Невалидный Task id → invalid_argument (store и getByTaskId).
    bool threwEmpty = false;
    try {
        store.store(makeSucceeded("", "x"));
    } catch (const std::invalid_argument&) {
        threwEmpty = true;
    }
    bool threwBlank = false;
    try {
        store.store(makeSucceeded("   ", "x"));
    } catch (const std::invalid_argument&) {
        threwBlank = true;
    }
    bool threwGetEmpty = false;
    try {
        store.getByTaskId("");
    } catch (const std::invalid_argument&) {
        threwGetEmpty = true;
    }
    bool threwGetBlank = false;
    try {
        store.getByTaskId("\t \n");
    } catch (const std::invalid_argument&) {
        threwGetBlank = true;
    }
    check("invalid Task ids rejected before persistence (store/getByTaskId)",
          threwEmpty && threwBlank && threwGetEmpty && threwGetBlank);

    // Состояние не изменилось после отказов.
    check("invalid-id rejections left stored state unchanged",
          store.getByTaskId("task-kt").size() == 2);
}

// --- Конструирование: невалидный путь и отказы открытия --------------------------

void test_construction_failures()
{
    // Пустой путь и путь из пробелов → invalid_argument (категория 1).
    bool threwEmptyPath = false;
    try {
        ResultStore store("");
    } catch (const std::invalid_argument&) {
        threwEmptyPath = true;
    }
    bool threwBlankPath = false;
    try {
        ResultStore store("   ");
    } catch (const std::invalid_argument&) {
        threwBlankPath = true;
    }
    check("construction: empty/whitespace path rejected (invalid_argument)",
          threwEmptyPath && threwBlankPath);

    // Путь в несуществующем каталоге → ResultStoreError (открытие).
    TempDb td("openfail");
    const fs::path badPath = td.dir() / "no-such-dir" / "test.db";
    bool threwOpen = false;
    try {
        ResultStore store(badPath.string());
    } catch (const ResultStoreError&) {
        threwOpen = true;
    }
    check("construction: unopenable path reported as ResultStoreError", threwOpen);

    // Файл, не являющийся БД → ResultStoreError; файл не изменён.
    const fs::path junk = td.dir() / "junk.db";
    {
        std::ofstream out(junk, std::ios::binary | std::ios::trunc);
        out << "this is not a sqlite database";
    }
    const std::string before = readFileBytes(junk);
    bool threwJunk = false;
    try {
        ResultStore store(junk.string());
    } catch (const ResultStoreError&) {
        threwJunk = true;
    }
    const std::string after = readFileBytes(junk);
    check("construction: non-database file rejected, file not modified",
          threwJunk && before == after);

    // Существующий пустой файл (user_version = 0) → отклонён (дизайн §5.6).
    const fs::path emptyFile = td.dir() / "empty.db";
    {
        std::ofstream out(emptyFile, std::ios::binary | std::ios::trunc);
    }
    bool threwEmptyFile = false;
    try {
        ResultStore store(emptyFile.string());
    } catch (const ResultStoreError&) {
        threwEmptyFile = true;
    }
    check("construction: existing file with user_version != 1 rejected", threwEmptyFile);
}

// --- Валидация схемы существующей БД (дизайн §5.7) -------------------------------

void test_schema_validation()
{
    TempDb td("schema");

    // Базовая согласованная схема, создаваемая «вручную» (как создал бы
    // компонент): таблица + индекс + user_version = 1.
    const char* goodSchema =
        "CREATE TABLE results ("
        "  id              INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  task_id         TEXT    NOT NULL,"
        "  outcome         INTEGER NOT NULL,"
        "  response_text   TEXT,"
        "  provider_identity TEXT,"
        "  created_at_ns   INTEGER NOT NULL"
        ");"
        "CREATE INDEX idx_results_task_id ON results (task_id);"
        "PRAGMA user_version = 1;";

    auto expectRejection = [&](const char* tag, const std::string& setupSql) {
        const fs::path db = td.dir() / (std::string(tag) + ".db");
        runRawSql(db, setupSql.c_str(), /*create=*/true);
        const std::string before = readFileBytes(db);
        bool threw = false;
        try {
            ResultStore store(db.string());
        } catch (const ResultStoreError&) {
            threw = true;
        }
        const std::string after = readFileBytes(db);
        check((std::string("schema validation rejects: ") + tag).c_str(),
              threw && before == after);
    };

    // Согласованная схема принимается (второе конструирование на файле
    // компонента — отдельная проверка ниже; здесь — вручную созданная).
    {
        const fs::path db = td.dir() / "good.db";
        runRawSql(db, goodSchema, true);
        bool ok = true;
        try {
            ResultStore store(db.string());
            const ResultReference ref = store.store(makeSucceeded("t-good", "x"));
            ok = store.getByReference(ref).kind == ReferenceLookup::Kind::Found;
        } catch (...) {
            ok = false;
        }
        check("schema validation accepts conforming existing database", ok);
    }

    // user_version = 2 → отклонён.
    expectRejection("version2", std::string(goodSchema) + "PRAGMA user_version = 2;");

    // Нет таблицы results (user_version = 1).
    expectRejection("no_table", "PRAGMA user_version = 1;");

    // Упущен столбец (provider_identity).
    expectRejection("missing_column",
        "CREATE TABLE results ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  task_id TEXT NOT NULL,"
        "  outcome INTEGER NOT NULL,"
        "  response_text TEXT,"
        "  created_at_ns INTEGER NOT NULL"
        ");"
        "CREATE INDEX idx_results_task_id ON results (task_id);"
        "PRAGMA user_version = 1;");

    // Изменён тип столбца (task_id INTEGER вместо TEXT).
    expectRejection("wrong_type",
        "CREATE TABLE results ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  task_id INTEGER NOT NULL,"
        "  outcome INTEGER NOT NULL,"
        "  response_text TEXT,"
        "  provider_identity TEXT,"
        "  created_at_ns INTEGER NOT NULL"
        ");"
        "CREATE INDEX idx_results_task_id ON results (task_id);"
        "PRAGMA user_version = 1;");

    // Нет индекса по task_id.
    expectRejection("no_index",
        "CREATE TABLE results ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  task_id TEXT NOT NULL,"
        "  outcome INTEGER NOT NULL,"
        "  response_text TEXT,"
        "  provider_identity TEXT,"
        "  created_at_ns INTEGER NOT NULL"
        ");"
        "PRAGMA user_version = 1;");

    // Явный индекс UNIQUE по task_id (F2: отклоняется).
    expectRejection("unique_index",
        "CREATE TABLE results ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  task_id TEXT NOT NULL,"
        "  outcome INTEGER NOT NULL,"
        "  response_text TEXT,"
        "  provider_identity TEXT,"
        "  created_at_ns INTEGER NOT NULL"
        ");"
        "CREATE UNIQUE INDEX uniq_task ON results (task_id);"
        "PRAGMA user_version = 1;");

    // Inline UNIQUE constraint → autoindex (F2: тоже отклоняется).
    expectRejection("inline_unique",
        "CREATE TABLE results ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  task_id TEXT NOT NULL UNIQUE,"
        "  outcome INTEGER NOT NULL,"
        "  response_text TEXT,"
        "  provider_identity TEXT,"
        "  created_at_ns INTEGER NOT NULL"
        ");"
        "CREATE INDEX idx_results_task_id ON results (task_id);"
        "PRAGMA user_version = 1;");

    // Неверный primary key (task_id вместо id).
    expectRejection("wrong_pk",
        "CREATE TABLE results ("
        "  id INTEGER,"
        "  task_id TEXT NOT NULL PRIMARY KEY,"
        "  outcome INTEGER NOT NULL,"
        "  response_text TEXT,"
        "  provider_identity TEXT,"
        "  created_at_ns INTEGER NOT NULL"
        ");"
        "CREATE INDEX idx_results_task_id ON results (task_id);"
        "PRAGMA user_version = 1;");

    // Файл, созданный компонентом, повторно открывается (схема принимается).
    {
        const fs::path db = td.dir() / "component.db";
        {
            ResultStore store(db.string());
            store.store(makeSucceeded("t-reopen", "x"));
        }
        bool ok = true;
        try {
            ResultStore store(db.string());
            ok = store.getByTaskId("t-reopen").size() == 1;
        } catch (...) {
            ok = false;
        }
        check("schema validation: component-created database reopens cleanly", ok);
    }
}

// --- Инъекция триггера отказа записи (дизайн §9.4, C4) ----------------------------

void test_trigger_injected_failure()
{
    TempDb td("trigger");
    ResultStore store(td.db().string());

    // Эталонная запись через компонент.
    const ResultReference baseline = store.store(makeSucceeded("task-trig", "baseline"));

    // Тест сеет failure trigger своим соединением (RAISE(ABORT) →
    // SQLITE_CONSTRAINT; дизайн §9.4, F1).
    runRawSql(td.db(),
        "CREATE TRIGGER inject_failure BEFORE INSERT ON results "
        "BEGIN SELECT RAISE(ABORT, 'test-injected'); END;");

    // Валидация схемы терпит planted trigger (проверяет присутствие
    // ожидаемых структур, не отсутствие дополнительных объектов).
    bool reopenOk = true;
    try {
        ResultStore second(td.db().string());
    } catch (...) {
        reopenOk = false;
    }
    check("schema validation tolerates planted trigger", reopenOk);

    // store → ResultStoreError; частичной записи нет.
    bool threw = false;
    try {
        store.store(makeSucceeded("task-trig", "should fail"));
    } catch (const ResultStoreError&) {
        threw = true;
    }
    check("trigger-injected store failure reported as ResultStoreError", threw);

    // Эталонная запись цела и доступна; новых записей нет.
    const std::vector<StoredResult> results = store.getByTaskId("task-trig");
    bool baselineOk = results.size() == 1 && results[0].reference == baseline &&
        results[0].response_text.has_value() && *results[0].response_text == "baseline";
    check("failed store left no partial record; baseline intact", baselineOk);

    // Удаление trigger → следующий store успешен (инъекция, а не повреждение;
    // retry после отказа — свежая попытка, создающая ровно одну запись).
    runRawSql(td.db(), "DROP TRIGGER inject_failure;");
    bool retryOk = true;
    ResultReference afterRef;
    try {
        afterRef = store.store(makeSucceeded("task-trig", "after removal"));
    } catch (...) {
        retryOk = false;
    }
    const std::vector<StoredResult> afterResults = store.getByTaskId("task-trig");
    retryOk = retryOk && afterResults.size() == 2 && afterRef != baseline;
    check("successful store after trigger removal creates exactly one record", retryOk);
}

// --- Idempotency / retry safety (C5 §6.4) ----------------------------------------

void test_not_idempotent()
{
    TempDb td("idemp");
    ResultStore store(td.db().string());

    // Повторные эквивалентные записи создают разные references.
    const ResultReference r1 = store.store(makeSucceeded("task-idem", "same"));
    const ResultReference r2 = store.store(makeSucceeded("task-idem", "same"));
    check("store is not idempotent: equivalent content creates distinct records",
          r1 != r2 && store.getByReference(r1).kind == ReferenceLookup::Kind::Found &&
          store.getByReference(r2).kind == ReferenceLookup::Kind::Found);
}

// --- Restart durability: настоящая граница процесса (дизайн §9.3) -----------------

void test_restart_process_boundary(const char* exeArgv0)
{
    TempDb td("restart");
    const fs::path reffile = td.dir() / "child_ref.txt";

    // Дочерний процесс: конструирует ResultStore (production clock),
    // пишет запись, кладёт reference в файл, полностью завершается.
    const fs::path exe = fs::absolute(fs::path(exeArgv0));
    const std::string db = td.db().string();
    const std::string task = "task-restart";
    const std::string text = "written by child process";
    const std::string refPath = reffile.string();

    pid_t pid = fork();
    if (pid == 0) {
        char* args[] = {
            const_cast<char*>(exe.c_str()),
            const_cast<char*>("--child-store"),
            const_cast<char*>(db.c_str()),
            const_cast<char*>(task.c_str()),
            const_cast<char*>(text.c_str()),
            const_cast<char*>(refPath.c_str()),
            nullptr,
        };
        execv(exe.c_str(), args);
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    const bool childExited = WIFEXITED(status) && WEXITSTATUS(status) == 0;
    check("restart: child process stored the record and exited cleanly", childExited);

    if (!childExited) {
        return;
    }

    // Родительский процесс: НОВЫЙ ResultStore на том же файле (настоящая
    // граница процесса — соединение дочернего процесса закрыто при exit).
    ResultStore store(td.db().string());
    const std::string childRef = readFileBytes(reffile);
    ReferenceLookup l = store.getByReference(childRef);

    const bool ok = l.kind == ReferenceLookup::Kind::Found && l.result.has_value() &&
        l.result->task_id == task &&
        l.result->response_text.has_value() && *l.result->response_text == text &&
        l.result->provider_identity.has_value() &&
        *l.result->provider_identity == "child-provider" &&
        l.result->outcome == Outcome::Succeeded;
    check("restart: record retrieved after process boundary, content and association intact", ok);

    // Supplementary: same-process reopen variant (дизайн §9.3, п.3).
    {
        ResultStore second(td.db().string());
        const std::vector<StoredResult> all = second.getByTaskId(task);
        check("restart: same-process reopen observes the persisted record",
              all.size() == 1 && all[0].reference == childRef);
    }
}

// --- No-status: отсутствующий текст не несёт sent/processed claim ----------------

void test_no_status_semantics()
{
    TempDb td("nostatus");
    ResultStore store(td.db().string());

    // ProviderUnavailable без текста: отсутствие текста — единственное
    // представление; никаких производных полей/флагов у StoredResult нет
    // (type-surface: проверка на уровне компиляции — поля ограничены C5 §3.2).
    const ResultReference ref = store.store(makeProviderUnavailable("task-ns"));
    ReferenceLookup l = store.getByReference(ref);
    const bool ok = l.kind == ReferenceLookup::Kind::Found && l.result.has_value() &&
        !l.result->response_text.has_value();
    check("no-status: ProviderUnavailable record carries absent text, no derived claim", ok);
}

int main(int argc, char** argv)
{
    // Режим дочернего процесса для теста перезапуска (дизайн §9.3).
    if (argc >= 2 && std::strcmp(argv[1], "--child-store") == 0) {
        return childStoreMode(argc, argv);
    }

    test_round_trip_all_outcomes();
    test_controlled_clock_fixed();
    test_controlled_clock_stepping();
    test_production_clock_window();
    test_multiple_results_per_task();
    test_retrieval_independence();
    test_immutability_and_association();
    test_returned_copy_independence();
    test_reference_lookup_invariant();
    test_reference_canonical_parsing();
    test_kind_text_correspondence();
    test_construction_failures();
    test_schema_validation();
    test_trigger_injected_failure();
    test_not_idempotent();
    test_restart_process_boundary(argv[0]);
    test_no_status_semantics();

    if (t_failures > 0) {
        std::printf("%d TEST FAILURES\n", t_failures);
        return 1;
    }
    std::printf("ALL RESULT STORE CONTRACT TESTS PASSED\n");
    return 0;
}
