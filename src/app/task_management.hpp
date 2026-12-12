#pragma once

// ADR-CONTRACT-003 — интерфейс Task Management (Tier 2, Approved).
// Реализация: STATIC (STRATA D1); типы результатов: RT-1 (STRATA D2).
// Публичная граница компонента: заголовок НЕ включает заголовки Repository —
// инвариант component-boundaries.md («consumer не получает Repository как
// compile/interface dependency через Task Management»).

#include "task.hpp" // adr::core::Task, TaskStatus (публичный корень включений adr_core)

#include <optional>
#include <string>

namespace adr::repo {
class TaskRepository; // только forward-declaration — полный тип нужен в .cpp
}

namespace adr::app {

// Типы результатов — STRATA RT-1: по одной небольшой структуре исходов на
// операцию; имена Kind дословно повторяют словарь контракта (C3 §4.4, §6.1).

struct CreateResult {
    enum class Kind { Created, Conflict }; // C3 §6.1
    Kind kind;
    core::Task task; // оба исхода несут копию Task (C3 §4.4)
};

struct GetResult {
    enum class Kind { Found, NotFound }; // C3 §6.1
    Kind kind;
    std::optional<core::Task> task; // присутствует только при Found (C3 §4.4)
};

struct TransitionResult {
    enum class Kind { Applied, NotPermitted, NotFound }; // C3 §6.1
    Kind kind;
    std::optional<core::Task> task; // присутствует только при Applied (C3 §4.3)
    core::TaskStatus currentStatus{core::TaskStatus::Pending};      // значим только при NotPermitted (C3 §4.3)
    core::TaskStatus proposedNextStatus{core::TaskStatus::Pending}; // значим только при NotPermitted
};

// Контролируемая граница Task Management (C3 §1, §2). Единственная точка
// доступа потребителя к управляемым операциям Task Management; Repository — внутренняя
// зависимость, потребителю не экспонируется (C3 §2.4).
class TaskManagement {
public:
    // Injection contract A1 (OQ-1): невладеющая ссылка. Task Management не
    // принимает владение, не продлевает время жизни, не уничтожает и не
    // передаёт Repository.
    explicit TaskManagement(repo::TaskRepository& repository);

    // C3 §4.1: валидация через конструирование Domain, проверка существования,
    // сохранение ровно один раз. Существующую Task никогда не перезаписывает.
    CreateResult Create(std::string id, std::string description);

    // C3 §4.2: наблюдение; отсутствие записи — нормальный исход NotFound,
    // не исключение. Возвращает независимую копию.
    GetResult Get(std::string id);

    // C3 §4.3: контролируемый переход жизненного цикла. Допустимость
    // делегируется сущности Domain — единственный источник истины; Task
    // Management не переопределяет правила переходов.
    TransitionResult Transition(std::string id, core::TaskStatus proposedNextStatus);

    // Других публичных членов нет (C3 §2.3, §5.2, §13): нет сырых save/remove,
    // ни одна операция не принимает Task от вызывающей стороны, нет
    // рекомендательной поверхности.

private:
    repo::TaskRepository& repo_;
};

} // namespace adr::app
