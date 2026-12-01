// Тесты доменной модели Task (adr::core).
// Встроенный хэндлер проверок без сторонних фреймворков: каждый check —
// всегда выполняющаяся проверка (не зависит NDEBUG), а код возврата ноль только
// при отсутствии ошибок. Сообщением об ошибке служит само проверяемое выражение.

#include "core/task.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

using adr::core::Task;
using adr::core::TaskStatus;
using TimePoint = Task::TimePoint;

namespace {

int g_checks = 0;
int g_failures = 0;

// Макрос: первым аргументом — условие. #__VA_ARGS__ даёт текст проверки.
#define check(...)                                                           \
    do {                                                                     \
        ++g_checks;                                                          \
        if (!(__VA_ARGS__)) {                                                \
            ++g_failures;                                                    \
            std::cerr << "FAIL: " << #__VA_ARGS__ << "  (" << __FILE__       \
                      << ":" << __LINE__ << ")\n";                           \
        }                                                                    \
    } while (0)

// Проверяет конкретный тип исключения. Любой другой тип — провал.
void throwsInvalidArgument(const char* file, int line, auto&& statement)
{
    ++g_checks;
    bool ok = false;
    try {
        statement();
    } catch (const std::invalid_argument&) {
        ok = true;
    } catch (...) {
        ok = false; // неожиданный тип исключения
    }
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: expected std::invalid_argument  (" << file
                  << ":" << line << ")\n";
    }
}

std::vector<TaskStatus> allStates()
{
    return {TaskStatus::Pending, TaskStatus::InProgress, TaskStatus::Blocked,
            TaskStatus::Completed, TaskStatus::Failed, TaskStatus::Cancelled};
}

TimePoint at(std::int64_t seconds)
{
    using namespace std::chrono;
    return Task::Clock::time_point(duration<std::int64_t>{seconds});
}

// Моделирует путь к заданному состоянию по допустимым переходам.
Task reach(TaskStatus target)
{
    Task t("R", "route", at(0), at(0));
    if (target == TaskStatus::Pending)     return t;
    t.transitionTo(TaskStatus::InProgress);
    if (target == TaskStatus::InProgress)  return t;
    // InProgress -> {Blocked, Completed, Failed, Cancelled} — все разрешены.
    t.transitionTo(target);
    return t;
}

// Независимая (вручную перечисленная) таблица допустимых переходов.
// Намеренно не использует adr::core::isTransitionAllowed, чтобы не проверять
// таблицу через саму себя.
bool expectedAllowed(TaskStatus from, TaskStatus to)
{
    if (from == to) return true; // повторный переход в то же состояние — no-op
    static const std::array<std::pair<TaskStatus, TaskStatus>, 9> kAllowed = {{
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
    for (const auto& p : kAllowed) {
        if (p.first == from && p.second == to) return true;
    }
    return false;
}

} // namespace

int main()
{
    const char* file = __FILE__;

    // ---- Создание задачи, начальный статус, сохранение данных ----------
    {
        Task::TimePoint before = Task::Clock::now();
        Task t("T-1", "Fix the leaking valve");
        Task::TimePoint after = Task::Clock::now();

        check(t.id() == "T-1");
        check(t.description() == "Fix the leaking valve");
        check(t.status() == TaskStatus::Pending);
        check(t.statusText() == "Pending");
        check(!t.isTerminal());
        // Время создания — собственное, в интервале [before, after].
        // Детерминированно обнаруживает старый глобальный timestamp.
        check(t.createdAt() >= before);
        check(t.createdAt() <= after);
    }

    // ---- Валидация: пустой и пробельный ID / описание ------------------
    {
        throwsInvalidArgument(file, __LINE__, [&] { Task("", "desc"); });
        throwsInvalidArgument(file, __LINE__, [&] { Task("   ", "desc"); });
        throwsInvalidArgument(file, __LINE__, [&] { Task("T-1", ""); });
        throwsInvalidArgument(file, __LINE__, [&] { Task("T-1", "  \n\t "); });
    }

    // ---- Валидация порядка временных меток -----------------------------
    {
        // modifiedAt < createdAt должно отвергаться.
        throwsInvalidArgument(file, __LINE__, [&] {
            Task("T-bad", "desc", at(100), at(50));
        });
    }

    // ---- Временные метки: сохранение и рост при переходе ---------------
    {
        const TimePoint t0 = at(1000);
        Task t("T-2", "Describe the protocol", t0, t0);
        check(t.createdAt() == t0);
        check(t.modifiedAt() == t0);

        check(t.transitionTo(TaskStatus::InProgress));
        check(t.status() == TaskStatus::InProgress);
        check(t.modifiedAt() > t0);
        check(t.modifiedAt() >= t.createdAt());
    }

    // ---- Монотонность метки при переходе (защита от регрессии часов) ---
    {
        // modifiedAt намеренно далеко в будущем, чем Clock::now().
        const TimePoint future = at(1'000'000);
        Task t("T-mono", "future modified", at(1000), future);
        check(t.transitionTo(TaskStatus::InProgress));
        // Даже если системные часы меньше future, метка не должна уменьшиться.
        check(t.modifiedAt() >= future);
    }

    // ---- Исчерпывающая проверка всех переходов (независимая таблица) ---
    // Ожидаемый результат вычисляется через expectedAllowed(), а не через
    // adr::core::isTransitionAllowed.
    {
        const auto states = allStates();
        for (TaskStatus from : states) {
            for (TaskStatus to : states) {
                Task t = reach(from);
                check(t.status() == from);
                const TimePoint modifiedBefore = t.modifiedAt();
                const TaskStatus statusBefore = t.status();

                const bool allowed = expectedAllowed(from, to);
                bool applied = t.transitionTo(to);
                check(applied == allowed);

                if (allowed && from != to) {
                    check(t.status() == to);
                    check(t.modifiedAt() >= modifiedBefore);
                } else {
                    // either same-state no-op, or forbidden transition
                    check(t.status() == statusBefore);
                    check(t.modifiedAt() == modifiedBefore);
                }
            }
        }
    }

    // ---- Терминальность конечных состояний ------------------------------
    {
        for (TaskStatus term : {TaskStatus::Completed, TaskStatus::Failed,
                                TaskStatus::Cancelled}) {
            Task t = reach(term);
            check(t.isTerminal());
            for (TaskStatus next : allStates()) {
                if (next == term) {
                    check(t.transitionTo(next) == true);
                } else {
                    check(!t.transitionTo(next));
                }
            }
        }
    }

    // ---- Повторный переход в то же состояние (no-op) --------------------
    {
        Task t("T", "x", at(5), at(5));
        check(t.transitionTo(TaskStatus::Pending));
        check(t.status() == TaskStatus::Pending);
        check(t.modifiedAt() == at(5));
    }

    // ---- Round-trip текстового представления ----------------------------
    {
        for (TaskStatus s : allStates()) {
            auto parsed =
                adr::core::statusFromString(adr::core::statusName(s));
            check(parsed.has_value() && *parsed == s);
        }
        check(adr::core::statusFromString("nonsense").has_value() == false);
    }

    // ---- reconstitute(): restore all six statuses exactly ---------------
    // reconstitute sets the status directly, bypassing the lifecycle, so it
    // can restore any status including terminal ones. Timestamps are restored
    // exactly (created != modified here to prove no conflation).
    {
        const std::array<TaskStatus, 6> statuses = {
            TaskStatus::Pending,     TaskStatus::InProgress,
            TaskStatus::Blocked,     TaskStatus::Completed,
            TaskStatus::Failed,      TaskStatus::Cancelled};
        for (TaskStatus s : statuses) {
            const TimePoint created = at(1000);
            const TimePoint modified = at(2000);
            Task t =
                Task::reconstitute("R", "desc", s, created, modified);
            check(t.id() == "R");
            check(t.description() == "desc");
            check(t.status() == s);
            check(t.statusText() == std::string{adr::core::statusName(s)});
            check(t.createdAt() == created);
            check(t.modifiedAt() == modified);
            check(t.modifiedAt() >= t.createdAt());
        }
    }

    // ---- reconstitute(): not a lifecycle transition ---------------------
    // Pending -> Blocked is forbidden via transitionTo, but reconstitute must
    // restore Blocked directly. Proves this is a state factory, not a move.
    {
        Task t = Task::reconstitute(
            "R", "desc", TaskStatus::Blocked, at(1), at(1));
        check(t.status() == TaskStatus::Blocked);
        check(!t.isTerminal());
    }

    // ---- reconstitute(): does not correct or regenerate timestamps ------
    // Unlike transitionTo, reconstitute must not bump modifiedAt to now().
    // A far-past modifiedAt must survive unchanged (deterministic check).
    {
        const TimePoint created = at(1000);
        const TimePoint modified = at(2000);
        Task t = Task::reconstitute(
            "K", "desc", TaskStatus::Completed, created, modified);
        check(t.status() == TaskStatus::Completed);
        check(t.isTerminal());
        check(t.createdAt() == created);
        check(t.modifiedAt() == at(2000));
        // Re-reading must not mutate the object.
        check(t.modifiedAt() == at(2000));
        check(t.createdAt() == created);
    }

    // ---- reconstitute(): reject blank/empty id and description ----------
    {
        throwsInvalidArgument(file, __LINE__, [&] {
            (void)Task::reconstitute("", "desc", TaskStatus::Pending, at(1), at(1));
        });
        throwsInvalidArgument(file, __LINE__, [&] {
            (void)Task::reconstitute("   ", "desc", TaskStatus::Pending, at(1), at(1));
        });
        throwsInvalidArgument(file, __LINE__, [&] {
            (void)Task::reconstitute("R", "", TaskStatus::Pending, at(1), at(1));
        });
        throwsInvalidArgument(file, __LINE__, [&] {
            (void)Task::reconstitute("R", " \n\t ", TaskStatus::Pending, at(1), at(1));
        });
    }

    // ---- reconstitute(): reject unknown TaskStatus ----------------------
    {
        const TaskStatus bogus = static_cast<TaskStatus>(99);
        throwsInvalidArgument(file, __LINE__, [&] {
            (void)Task::reconstitute("R", "desc", bogus, at(1), at(1));
        });
    }

    // ---- reconstitute(): reject modifiedAt < createdAt ------------------
    {
        throwsInvalidArgument(file, __LINE__, [&] {
            (void)Task::reconstitute("R", "desc", TaskStatus::Pending, at(100), at(50));
        });
    }

    std::cout << "\n" << (g_checks - g_failures) << "/" << g_checks
              << " checks passed\n";
    if (g_failures > 0) {
        std::cerr << g_failures << " check(s) FAILED\n";
    }
    return g_failures == 0 ? 0 : 1;
}
