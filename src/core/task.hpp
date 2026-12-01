#pragma once

#include <array>
#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace adr::core {

// Состоянии задачи. Терминальные состояния: Completed, Failed, Cancelled.
enum class TaskStatus {
    Pending,
    InProgress,
    Blocked,
    Completed,
    Failed,
    Cancelled,
};

// Текстовое представление статуса (устойчивое, для сериализации/логов).
[[nodiscard]] constexpr std::string_view statusName(TaskStatus status) noexcept
{
    switch (status) {
        case TaskStatus::Pending:     return "Pending";
        case TaskStatus::InProgress:  return "InProgress";
        case TaskStatus::Blocked:     return "Blocked";
        case TaskStatus::Completed:   return "Completed";
        case TaskStatus::Failed:      return "Failed";
        case TaskStatus::Cancelled:   return "Cancelled";
    }
    return "Unknown";
}

// Обратное преобразование. Возвращает std::nullopt, если строка неизвестна.
[[nodiscard]] std::optional<TaskStatus> statusFromString(std::string_view name);

// Таблица допустимых переходов. Одно место, прямо соответствующее спецификации
// жизненного цикла; при изменении правил правится здесь же.
struct TaskTransition {
    TaskStatus from;
    TaskStatus to;
};

inline constexpr std::array<TaskTransition, 9> kAllowedTransitions = {{
    {TaskStatus::Pending,     TaskStatus::InProgress},
    {TaskStatus::Pending,     TaskStatus::Cancelled},
    {TaskStatus::InProgress,  TaskStatus::Blocked},
    {TaskStatus::InProgress,  TaskStatus::Completed},
    {TaskStatus::InProgress,  TaskStatus::Failed},
    {TaskStatus::InProgress,  TaskStatus::Cancelled},
    {TaskStatus::Blocked,     TaskStatus::InProgress},
    {TaskStatus::Blocked,     TaskStatus::Failed},
    {TaskStatus::Blocked,     TaskStatus::Cancelled},
}};

// Проверка допустимости перехода между ДВУМЯ разными состояниями.
// Переход в то же состояние этой функцией не проверяется (он — no-op).
[[nodiscard]] inline bool isTransitionAllowed(TaskStatus from, TaskStatus to) noexcept
{
    for (const TaskTransition& t : kAllowedTransitions) {
        if (t.from == from && t.to == to) {
            return true;
        }
    }
    return false;
}

// Терминальное состояние не имеет исходящих переходов.
[[nodiscard]] constexpr bool isTerminal(TaskStatus status) noexcept
{
    return status == TaskStatus::Completed ||
           status == TaskStatus::Failed ||
           status == TaskStatus::Cancelled;
}

// Doменная сущность задачи.
//
// Инварианты:
//   - id и description не пусты и не состоят только из пробелов (проверяется
//     в конструкторе);
//   - статус меняется только через transitionTo;
//   - modifiedAt всегда >= createdAt.
class Task {
public:
    using Clock = std::chrono::system_clock;
    using TimePoint = Clock::time_point;

    // Основной конструктор с валидацией входных данных.
    Task(std::string id, std::string description);

    // Конструктор с явными метками времени (для тестов и воспроизводимости).
    Task(std::string id,
         std::string description,
         TimePoint createdAt,
         TimePoint modifiedAt);

    // Фабрика восстановления произвольного сохранённого состояния (например,
    // из репозитория). Проверяет непустые id/description, известный статус и
    // modifiedAt >= createdAt. Восстанавливает все поля точно, не проходя через
    // жизненный цикл: не вызывает transitionTo и не корректирует метки. Это
    // фабрика состояния, а не обход доменных правил.
    [[nodiscard]] static Task reconstitute(std::string id,
                                           std::string description,
                                           TaskStatus status,
                                           TimePoint createdAt,
                                           TimePoint modifiedAt);

    // Переход в другое состояние.
    //   - в то же состояние: no-op, возвращает true (инвариант п.3);
    //   - из терминального состояния: отклоняется, возвращает false;
    //   - недопустимый переход: отклоняется, объект не меняется, false;
    //   - допустимый переход: обновляет статус и modifiedAt, возвращает true.
    bool transitionTo(TaskStatus next);

    // Accessors.
    [[nodiscard]] const std::string& id() const noexcept { return id_; }
    [[nodiscard]] const std::string& description() const noexcept { return description_; }
    [[nodiscard]] TaskStatus status() const noexcept { return status_; }
    [[nodiscard]] TimePoint createdAt() const noexcept { return createdAt_; }
    [[nodiscard]] TimePoint modifiedAt() const noexcept { return modifiedAt_; }

    [[nodiscard]] std::string statusText() const
    {
        return std::string{adr::core::statusName(status_)};
    }
    [[nodiscard]] bool isTerminal() const noexcept
    {
        return adr::core::isTerminal(status_);
    }

private:

    std::string id_;
    std::string description_;
    TaskStatus status_{TaskStatus::Pending};
    TimePoint createdAt_;
    TimePoint modifiedAt_;
};

} // namespace adr::core
