#pragma once

// Общий тестовый контракт репозитора задач.
//
// Это не фреймворок и не реализация — шаблонная функция, которая проверяет
// только согласованный контракт TaskRepository. Проходить её обязаны обе
// реализации: InMemory (это упражнение) и будущий SQLite-адаптер. То, что
// отличается по реализации (тип ошибки, устойчивость к перезапуску), вынесено
// в отдельные файлы тестов, а не в этот контракт.

#include "core/task.hpp"
#include "repo/task_repository.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <utility>

namespace adr::repo::testing {

// Счётчики общего хэндлера проверок. `inline` — чтобы безопасно подключать
// контракт из нескольких translation unit без нарушения ODR.
inline int g_checks = 0;
inline int g_failures = 0;

// Проверка-условие. Сообщением служит само проверяемое выражение.
#define REPO_CHECK(...)                                                        \
    do {                                                                       \
        ++adr::repo::testing::g_checks;                                        \
        if (!(__VA_ARGS__)) {                                                  \
            ++adr::repo::testing::g_failures;                                  \
            std::cerr << "FAIL: " << #__VA_ARGS__ << "  (" << __FILE__         \
                      << ":" << __LINE__ << ")\n";                             \
        }                                                                      \
    } while (0)

using adr::core::Task;
using adr::core::TaskStatus;
using adr::core::statusName;
using TimePoint = Task::TimePoint;

// Метка времени на микросекундной сетке. Контракт намеренно оперирует
// микросекундами (а не нативной точностью system_clock, которая на macOS и
// Linux различается), чтобы общий тест был портативным. Значения содержат
// ненулевую микросекундной часть — так проверяется сохранение точности.
inline TimePoint at_us(std::int64_t microseconds)
{
    return TimePoint{std::chrono::microseconds{microseconds}};
}

// Строит задачу с ID `id` в достижимом из Pending состоянии `target`,
// повторяя реальный сценарий изменения домена (через transitionTo).
inline Task reach_status(std::string id, TaskStatus target)
{
    Task t(std::move(id), "builder");  // Pending
    switch (target) {
        case TaskStatus::Pending:
            return t;
        case TaskStatus::InProgress:
            t.transitionTo(TaskStatus::InProgress);
            return t;
        case TaskStatus::Blocked:
            t.transitionTo(TaskStatus::InProgress);
            t.transitionTo(TaskStatus::Blocked);
            return t;
        case TaskStatus::Completed:
            t.transitionTo(TaskStatus::InProgress);
            t.transitionTo(TaskStatus::Completed);
            return t;
        case TaskStatus::Failed:
            t.transitionTo(TaskStatus::InProgress);
            t.transitionTo(TaskStatus::Blocked);
            t.transitionTo(TaskStatus::Failed);
            return t;
        case TaskStatus::Cancelled:
            t.transitionTo(TaskStatus::InProgress);
            t.transitionTo(TaskStatus::Cancelled);
            return t;
    }
    return t;
}

// Возвращает число неудачных проверок (0 — контракт пройден).
template <class Repo>
int run_repository_contract(Repo& repo)
{
    // Считываем текущее накопленное значение, чтобы возвращать число
    // неудач именно этого запуска, а не суммарное по глобальному счётчику.
    const int failures_before = g_failures;
    // 1. Сохранение и получение с полным совпадением всех полей.
    {
        Task t("T-1", "Fix the leaking valve",
               at_us(1'000'000),    // createdAt  = 1.000000 s
               at_us(1'500'750));   // modifiedAt = 1.500750 s
        repo.save(t);
        auto got = repo.get("T-1");
        REPO_CHECK(got.has_value());
        if (got) {
            REPO_CHECK(got->id() == "T-1");
            REPO_CHECK(got->description() == "Fix the leaking valve");
            REPO_CHECK(got->status() == TaskStatus::Pending);
            REPO_CHECK(got->createdAt() == at_us(1'000'000));
            REPO_CHECK(got->modifiedAt() == at_us(1'500'750));
        }
    }

    // 2. Отсутствие задачи — std::nullopt.
    {
        REPO_CHECK(repo.get("does-not-exist").has_value() == false);
    }

    // 3. Upsert: повторное сохранение с тем же ID полностью заменяет
    //    предыдущее состояние — заменяются ВСЕ поля, а не только differing.
    //    Здесь меняются статус, описание и обе временные метки. reconstitute
    //    используется, чтобы зафиксировать статус и метки точно: transitionTo
    //    подменил бы modifiedAt на now(), что сломало бы сравнение с фиксанными
    //    значениями.
    {
        repo.save(Task::reconstitute(
            "T-2", "First version", TaskStatus::Pending,
            at_us(2'000'000), at_us(2'000'000)));
        repo.save(Task::reconstitute(
            "T-2", "Second version", TaskStatus::Blocked,
            at_us(2'100'000), at_us(2'200'300)));
        auto got = repo.get("T-2");
        REPO_CHECK(got.has_value());
        if (got) {
            REPO_CHECK(got->description() == "Second version");
            REPO_CHECK(got->status() == TaskStatus::Blocked);
            REPO_CHECK(got->createdAt() == at_us(2'100'000));
            REPO_CHECK(got->modifiedAt() == at_us(2'200'300));
        }
    }

    // 4/5/6. Удаление существующего, удаление отсутствующего, get после
    // удаления — nullopt.
    {
        repo.save(Task("T-3", "To be removed",
                       at_us(3'000'000), at_us(3'000'000)));
        REPO_CHECK(repo.remove("T-3") == true);       // 4: было удалено
        REPO_CHECK(repo.remove("T-3") == false);      // 5: снова нет
        REPO_CHECK(repo.remove("never-existed") == false);  // 5: и вовсе нет
        auto got = repo.get("T-3");
        REPO_CHECK(got.has_value() == false);         // 6: get -> nullopt
    }

    // 7. Временные метки не подменяются временем сохранения. 9. Точность на
    // микросекундной сетке (с ненулевой микросекундной частью) сохраняется.
    // Фиксированные метки сравнены со встроенными: если бы репозиторий
    // подставлял now(), сравнение с фиксированным значением упало бы без
    // сна и без привязки к реальному времени.
    {
        const TimePoint created = at_us(1'000'000'000);    // 1000.000000 s
        const TimePoint modified = at_us(1'000'500'250);   // 1000.500250 s
        repo.save(Task("T-4", "Timestamps", created, modified));
        auto got = repo.get("T-4");
        REPO_CHECK(got.has_value());
        if (got) {
            REPO_CHECK(got->createdAt() == created);
            REPO_CHECK(got->modifiedAt() == modified);
        }
    }

    // 8. Сохраняются все шесть статусов (и их текстовое представление).
    {
        const TaskStatus statuses[] = {
            TaskStatus::Pending, TaskStatus::InProgress, TaskStatus::Blocked,
            TaskStatus::Completed, TaskStatus::Failed, TaskStatus::Cancelled,
        };
        std::int64_t i = 0;
        for (TaskStatus s : statuses) {
            const std::string id = "S-" + std::to_string(i++);
            Task t = reach_status(id, s);
            repo.save(t);
            auto got = repo.get(id);
            REPO_CHECK(got.has_value());
            if (got) {
                REPO_CHECK(got->status() == s);
                REPO_CHECK(got->statusText() == statusName(s));
            }
        }
    }

    // Copy isolation: объект, возвращённый get(), — это копия. Его изменение
    // не должно менять состояние репозитория. Защищает и InMemory, и будущий
    // SQLite-адаптер.
    {
        repo.save(Task("T-5", "Copy isolation",
                       at_us(5'000'000), at_us(5'000'000)));
        auto probe = repo.get("T-5");
        REPO_CHECK(probe.has_value());
        if (probe) {
            probe->transitionTo(TaskStatus::InProgress);
        }
        auto again = repo.get("T-5");
        REPO_CHECK(again.has_value());
        if (again) {
            REPO_CHECK(again->status() == TaskStatus::Pending);
            REPO_CHECK(again->modifiedAt() == at_us(5'000'000));
        }
    }

    // 9. Timestamp near the representable-range boundary R (inside R). On this
    //    microsecond-resolution platform R extends to about +/-292 years from
    //    the epoch; 9e15 us (~285 years) lies inside R, so both adapters must
    //    preserve it exactly. This positively exercises the boundary that
    //    TimePoint::min()/max() lie OUTSIDE of (covered per-adapter below).
    {
        const std::int64_t boundary_us = 9'000'000'000'000'000LL;  // inside R
        const TimePoint bpos = at_us(boundary_us);
        const TimePoint bneg = at_us(-boundary_us);
        repo.save(Task("T-BPOS", "near boundary +", bpos, bpos));
        repo.save(Task("T-BNEG", "near boundary -", bneg, bneg));
        auto gp = repo.get("T-BPOS");
        auto gn = repo.get("T-BNEG");
        REPO_CHECK(gp.has_value() && gp->createdAt() == bpos &&
                   gp->modifiedAt() == bpos);
        REPO_CHECK(gn.has_value() && gn->createdAt() == bneg &&
                   gn->modifiedAt() == bneg);
    }

    return g_failures - failures_before;
}

} // namespace adr::repo::testing
