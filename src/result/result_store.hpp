#pragma once

// ADR-CONTRACT-005 — интерфейс Result Store (Tier 2, Approved).
// Публичная граница компонента adr_result_store: durable persistence и
// retrieval результатов исполнения с ассоциацией к исходной Task.
//
// Граница по владению (C5 §2.2): компонент владеет персистированными
// записями результатов и их ассоциацией с Task. Он не знает состояние Task
// (нет зависимости от adr_core, репозитория, Task Management), не вызывает
// провайдеров (нет зависимости от Model Provider Adapter), не выполняет
// update/delete операций (C5 §4.3, §9), не определяет provenance/retention/
// archival (C5 §8.3, §9) и не придаёт записям никаких статусов жизненного
// цикла (C5 §6.3).
//
// Механизм хранения (SQLite) — приватная деталь .cpp (PImpl): публичный
// заголовок не экспонирует ни SQLite-, ни иных типов, связанных с механизмом
// хранения (записанная граница: PRIVATE — concrete storage mechanism only;
// паттерн SQLite::SQLite3, private to adr_sqlite_repo).

#include <chrono>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace adr::result {

// Словарь исходов — имена дословно из C5 §3.2 / C4 §3.1. Значения ЯВНЫЕ
// (дизайн Rev 3 §3.1, C2): underlying type и каждое значение фиксированы
// здесь; сериализация/десериализация используют эти именованные значения,
// а не неявную последовательную нумерацию (дизайн §5.3).
enum class Outcome : int {
    Succeeded = 0,
    ProviderError = 1,
    ProviderUnavailable = 2,
};
// Compile-time pin: любое перенумерование ломает сборку (дизайн §3.1).
static_assert(static_cast<int>(Outcome::Succeeded) == 0);
static_assert(static_cast<int>(Outcome::ProviderError) == 1);
static_assert(static_cast<int>(Outcome::ProviderUnavailable) == 2);

// Идентификатор персистированной записи, назначаемый хранилищем (C5 §3.3,
// §3.4): opaque для вызывающей стороны; назначается и интерпретируется
// компонентом. Каноническое представление — десятичная строка положительного
// rowid (дизайн §4.2); парсинг заданных значений — правила дизайна §6.3.
using ResultReference = std::string;

// Вход store(). Содержит ровно caller-supplied содержимое C5 §3.2 без
// полей, назначаемых хранилищем: ни reference, ни creation timestamp
// (C5 §3.3 — вызывающая сторона не поставляет ни то, ни другое).
struct ResultInput {
    std::string task_id;                          // как поставлено вызывающей стороной; не валидируется против какой-либо Task (C5 §2.3, §3.1)
    Outcome outcome;                              // один из трёх видов
    std::optional<std::string> response_text;     // соответствие kind↔text принудительно в store (дизайн §4.3, Owner Reading A)
    std::optional<std::string> provider_identity; // записывается когда известна (C5 §3.2)
};

// Персистированная запись при retrieval (C5 §3.2): сохранённое содержимое
// плюс назначенные хранилищем reference и creation timestamp.
struct StoredResult {
    ResultReference reference;
    std::string task_id;
    Outcome outcome;
    std::optional<std::string> response_text;
    std::optional<std::string> provider_identity;
    using Clock = std::chrono::system_clock;      // C5 §6.5: системные часы, назначаются хранилищем
    Clock::time_point created_at;
};

// Исход getByReference() — установленная структура C3 §4.2 (RT-1):
// NotFound — нормальный, не-ошибочный исход (C5 §3.3).
// Конструирование controlled: конструктор приватен, две фабрики ниже —
// единственный путь создания. Точная семантика инварианта
//   kind == Found  ⇔  result.has_value():
// некорректные комбинации исключены при внешнем конструировании, а фабрики
// гарантируют, что каждый объект, возвращаемый компонентом, изначально
// удовлетворяет инварианту. Поля публичны, поэтому потребитель может
// мутировать собственную копию после возврата — сохранение инварианта
// после возврата есть соглашение об использовании, а не полная
// неизменяемость типа (F3; форма RT-1 сохранена).
struct ReferenceLookup {
    enum class Kind { Found, NotFound };

    // Единственный путь создания; обе гарантируют инвариант при рождении:
    static ReferenceLookup found(StoredResult result); // kind = Found; result set
    static ReferenceLookup notFound();                 // kind = NotFound; result empty

    Kind kind;                          // инвариант: Found ⇔ result.has_value()
    std::optional<StoredResult> result; // присутствует только при Found (C5 §4.2)

private:
    // Приватный параметризованный конструктор — вызывается только двумя
    // фабриками выше. Будучи user-declared, он также блокирует aggregate и
    // default construction: внешний код не может создать экземпляр — только
    // фабрики могут. Это исключает некорректные комбинации при
    // конструировании; оно не делает тип неизменяемым (F3).
    ReferenceLookup(Kind k, std::optional<StoredResult> r);
};

// Локальный тип ошибки компонента для сбоев механизма хранения (C5 §5.2).
// НОВЫЙ тип: StorageError репозитория НЕ переиспользуется — компонент не
// имеет зависимости от adr_repo_api, и StorageError принадлежит домену
// Repository (C5 §5.2).
class ResultStoreError : public std::runtime_error {
public:
    explicit ResultStoreError(std::string message);
};

// Класс Result Store. Публичная операция — ровно три (C5 §3.3):
// store, getByTaskId, getByReference. Никаких update/delete операций
// (C5 §4.3); никаких provenance/retention/archival (C5 §8.3, §9);
// никаких статусов жизненного цикла записей (C5 §6.3).
class ResultStore {
public:
    // Открывает (при необходимости создавая) файл базы SQLite по databasePath
    // и приводит его схему к текущей версии компонента (дизайн §5.6–§5.7).
    // - Пустой или состоящий только из пробелов путь: std::invalid_argument
    //   (категория 1 — установленное соглашение о валидации при конструировании;
    //   паттерн ModelProviderAdapter).
    // - Любой сбой открытия/схемы механизма хранения: ResultStoreError
    //   (категория 2, C5 §5.2 «open ... failures»).
    explicit ResultStore(std::string databasePath);
    ~ResultStore();

    // Копирование и перемещение запрещены: объект владеет живым соединением
    // SQLite (паттерн SQLiteTaskRepository, ModelProviderAdapter).
    ResultStore(const ResultStore&) = delete;
    ResultStore& operator=(const ResultStore&) = delete;
    ResultStore(ResultStore&&) = delete;
    ResultStore& operator=(ResultStore&&) = delete;

    // C5 §3.3 store(record) → Stored(reference). Персистит ровно одну запись;
    // при успехе возвращает назначенный хранилищем reference. Сбои —
    // исключениями (дизайн §8); частичная запись никогда не сообщается как
    // сохранённая (C5 §6.2). Невалидный Task id или несогласованное
    // соответствие kind↔text отклоняются std::invalid_argument ДО любой
    // попытки персистентации (C5 §4.1, §5.1; дизайн §4.3).
    [[nodiscard]] ResultReference store(const ResultInput& record);

    // C5 §3.3 getByTaskId(taskId) → results. Возвращает записи, ассоциированные
    // с данным Task id на момент вызова; id без сохранённых результатов даёт
    // пустой вектор — нормальный исход, не ошибка (C5 §3.3). Невалидный
    // Task id: std::invalid_argument до любого доступа (C5 §4.1, §5.1).
    // Порядок выдачи — факт реализации, не гарантия контракта (дизайн §6.2).
    [[nodiscard]] std::vector<StoredResult> getByTaskId(const std::string& taskId);

    // C5 §3.3 getByReference(reference) → Found(result) | NotFound.
    // Неизвестный reference — включая пустой, неканонический или
    // переполняющий — нормальный исход NotFound; C5 §4.1 не фиксирует
    // для этой операции ни одного precondition (дизайн §6.3).
    [[nodiscard]] ReferenceLookup getByReference(const ResultReference& reference);

private:
    struct Impl;                    // PImpl: sqlite3* handle, источник часов (дизайн §4.4), schema state — приватны для .cpp
    std::unique_ptr<Impl> impl_;

    // Внутренний test seam для controlled clock (C5 §6.5; дизайн §4.4) — НЕ
    // часть публичного API: потребители конструируют только через публичный
    // конструктор выше; этот overload достижим лишь из внутренней тестовой
    // фабрики, объявленной в result_store_test_support.hpp.
    ResultStore(std::string databasePath, std::chrono::system_clock::time_point (*now)());
    friend std::unique_ptr<ResultStore> makeResultStoreForTest(
        std::string databasePath, std::chrono::system_clock::time_point (*now)());
};

} // namespace adr::result
