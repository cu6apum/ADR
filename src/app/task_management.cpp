// ADR-CONTRACT-003 — реализация Task Management.
// Порядок валидации и записи: STRATA F-2/F-4; семантика исходов: C3 §4, §6, §7.

#include "task_management.hpp"

// Приватная зависимость adr_repo_api (STRATA D1, PRIVATE): полный тип TaskRepository
// нужен только здесь; публичный заголовок его не экспонирует.
#include "task_repository.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace adr::app {

namespace {

// Предикат валидности id — локальная копия доменного правила (STRATA D2,
// вариант (i)): непустой и не состоящий только из пробелов. adr_core не
// изменяется (STRATA D3/K0); поведение закреплено контрактными тестами.
bool isBlank(std::string_view s) noexcept
{
    return std::all_of(s.begin(), s.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
}

bool isValidId(const std::string& id) noexcept
{
    return !id.empty() && !isBlank(id);
}

// Валидность proposedNextStatus — механизм самого Domain: statusName возвращает
// "Unknown" для произвольного значения enum (тот же критерий, что использует
// Task::reconstitute). Невалидное значение отклоняется как std::invalid_argument
// (C3 §6.3 категория 1) независимо от существования Task (STRATA D4/F-3,
// Reading A).
bool isValidStatus(core::TaskStatus status) noexcept
{
    return core::statusName(status) != "Unknown";
}

} // namespace

TaskManagement::TaskManagement(repo::TaskRepository& repository)
    : repo_{repository}
{
}

CreateResult TaskManagement::Create(std::string id, std::string description)
{
    // STRATA F-4: конструирование через Domain — путь валидации (бросает
    // std::invalid_argument для невалидных id/description, C3 §5.1, §6.3
    // категория 1) и выполняется до любого обращения к Repository.
    core::Task task(std::move(id), std::move(description));

    // Проверка существования (C3 §4.1): существующая Task не перезаписывается;
    // исход Conflict несёт копию существующей записи и не выполняет запись.
    if (auto existing = repo_.get(task.id()); existing.has_value()) {
        return CreateResult{CreateResult::Kind::Conflict, std::move(*existing)};
    }

    // Ровно одна запись (C3 §7.2).
    repo_.save(task);
    return CreateResult{CreateResult::Kind::Created, std::move(task)};
}

GetResult TaskManagement::Get(std::string id)
{
    // C3 §5.1: невалидный id отклоняется до любого обращения к Repository.
    if (!isValidId(id)) {
        throw std::invalid_argument("Task id must not be empty or whitespace");
    }

    // C3 §4.2: отсутствие записи — нормальный исход, не исключение;
    // возвращается независимая копия.
    if (auto task = repo_.get(id); task.has_value()) {
        return GetResult{GetResult::Kind::Found, std::move(*task)};
    }
    return GetResult{GetResult::Kind::NotFound, std::nullopt};
}

TransitionResult TaskManagement::Transition(std::string id,
                                            core::TaskStatus proposedNextStatus)
{
    // C3 §5.1: невалидный id отклоняется до любого обращения к Repository.
    if (!isValidId(id)) {
        throw std::invalid_argument("Task id must not be empty or whitespace");
    }

    // STRATA D4/F-3 (Reading A): невалидный proposedNextStatus отклоняется
    // std::invalid_argument независимо от существования Task. Контракт требует
    // отказа до любой записи (C3 §6.3 категория 1); ранняя валидация также
    // избегает избыточного чтения — это свойство на уровне дизайна (STRATA F-2),
    // а не контрактное требование.
    if (!isValidStatus(proposedNextStatus)) {
        throw std::invalid_argument("unknown proposedNextStatus");
    }

    // C3 §4.3 шаги 1–2: чтение; отсутствие Task — нормальный исход, не ошибка.
    auto current = repo_.get(id);
    if (!current.has_value()) {
        return TransitionResult{TransitionResult::Kind::NotFound, std::nullopt};
    }

    // Шаг 3: допустимость делегируется сущности Domain — единственный источник
    // истины (C3 §4.3); правила переходов не переопределяются.
    core::Task task = std::move(*current);
    const core::TaskStatus currentStatus = task.status();
    if (!task.transitionTo(proposedNextStatus)) {
        // Исход NotPermitted (C3 §4.3): сохранённое состояние не меняется,
        // записи нет; полезная нагрузка — currentStatus и proposedNextStatus.
        return TransitionResult{TransitionResult::Kind::NotPermitted,
                                std::nullopt, currentStatus, proposedNextStatus};
    }

    // Шаг 4: ровно одна запись (C3 §7.2) — включая переход в то же состояние
    // (STRATA F-1: Applied, одна запись, modifiedAt не меняется — домен).
    repo_.save(task);
    return TransitionResult{TransitionResult::Kind::Applied, std::move(task)};
}

} // namespace adr::app
