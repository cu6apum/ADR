#include "core/task.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

namespace adr::core {

namespace {

bool isBlank(std::string_view s) noexcept
{
    return std::all_of(s.begin(), s.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
}

void validateIdentity(const std::string& id,
                      const std::string& description)
{
    if (id.empty() || isBlank(id)) {
        throw std::invalid_argument("Task id must not be empty or whitespace");
    }
    if (description.empty() || isBlank(description)) {
        throw std::invalid_argument(
            "Task description must not be empty or whitespace");
    }
}

} // namespace

Task::Task(std::string id, std::string description)
{
    validateIdentity(id, description);
    id_ = id;
    description_ = description;
    // Каждый экземпляр получает собственную метку в момент создания.
    createdAt_ = Clock::now();
    modifiedAt_ = createdAt_;
    status_ = TaskStatus::Pending;
}

Task::Task(std::string id,
           std::string description,
           TimePoint createdAt,
           TimePoint modifiedAt)
    : id_{std::move(id)},
      description_{std::move(description)},
      createdAt_{createdAt},
      modifiedAt_{modifiedAt}
{
    validateIdentity(id_, description_);
    if (modifiedAt_ < createdAt_) {
        throw std::invalid_argument(
            "modifiedAt must not be earlier than createdAt");
    }
    status_ = TaskStatus::Pending;
}

Task Task::reconstitute(std::string id,
                        std::string description,
                        TaskStatus status,
                        TimePoint createdAt,
                        TimePoint modifiedAt)
{
    // Статус должен быть известным: statusName возвращает "Unknown" для
    // произвольного значения enum (например, static_cast<TaskStatus>(99)).
    if (statusName(status) == "Unknown") {
        throw std::invalid_argument("unknown TaskStatus");
    }
    // Конструктор проверяет непустые id/description и modifiedAt >= createdAt.
    Task t(std::move(id), std::move(description), createdAt, modifiedAt);
    // Восстанавливаем сохранённый статус напрямую — это фабрика состояния,
    // а не переход по жизненному циклу.
    t.status_ = status;
    return t;
}

bool Task::transitionTo(TaskStatus next)
{
    // Переход в то же состояние — законный no-op (инвариант).
    if (next == status_) {
        return true;
    }
    // Терминальное состояние не имеет исходящих переходов.
    if (adr::core::isTerminal(status_)) {
        return false;
    }
    // Проверка по таблице допустимых переходов.
    if (!isTransitionAllowed(status_, next)) {
        return false;
    }
    status_ = next;
    // Защита от регрессии системных часов: метка неубывающая.
    modifiedAt_ = std::max(modifiedAt_, Clock::now());
    return true;
}

std::optional<TaskStatus> statusFromString(std::string_view name)
{
    if (name == "Pending")     return TaskStatus::Pending;
    if (name == "InProgress")  return TaskStatus::InProgress;
    if (name == "Blocked")     return TaskStatus::Blocked;
    if (name == "Completed")   return TaskStatus::Completed;
    if (name == "Failed")      return TaskStatus::Failed;
    if (name == "Cancelled")   return TaskStatus::Cancelled;
    return std::nullopt;
}

} // namespace adr::core
