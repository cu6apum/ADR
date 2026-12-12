// Контрактные тесты adr_task_management (STRATA Level A, T1–T10).
//
// Ожидания выводятся из контракта ADR-CONTRACT-003 (Approved), а не из
// реализации (ADR-STD-001 §5). Учёт чтений/записей — таблица STRATA F-5;
// после седа счётчики двойника сбрасываются, чтобы утверждения измеряли
// только поведение Task Management (дельта-учёт, паттерн repository_contract).
// Двойник Repository — тест-локальный (код реализации не изменяется);
// интеграционная проверка использует настоящий InMemoryTaskRepository.
//
// T10 (независимость от Stored Object / interaction-thread state) вакуален на
// уровне кода — ни того, ни другого не существует; предмет инспекции (набор
// зависимостей компонента) покрыт пробой P1 уровня B, см. отчёт задачи.

#include "task_management.hpp"

#include "in_memory_task_repository.hpp"
#include "task_repository.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace {

// ---------------------------------------------------------------------------
// Локальный хэндлар проверок — паттерн tests/repository_contract.hpp.
// ---------------------------------------------------------------------------

int g_checks = 0;
int g_failures = 0;

#define TM_CHECK(...)                                                          \
    do {                                                                       \
        ++g_checks;                                                            \
        if (!(__VA_ARGS__)) {                                                  \
            ++g_failures;                                                      \
            std::cerr << "FAIL: " << #__VA_ARGS__ << "  (" << __FILE__         \
                      << ":" << __LINE__ << ")\n";                             \
        }                                                                      \
    } while (0)

using adr::app::CreateResult;
using adr::app::GetResult;
using adr::app::TaskManagement;
using adr::app::TransitionResult;
using adr::core::Task;
using adr::core::TaskStatus;

// Метка времени на микросекундной сетке (паттерн repository_contract.hpp):
// тесты оперируют только точным равенством и отношением (STRATA T8/K0),
// значения wall-clock никогда не предполагаются.
using TimePoint = Task::TimePoint;

TimePoint at_us(std::int64_t microseconds)
{
    return TimePoint{std::chrono::microseconds{microseconds}};
}

constexpr std::array<TaskStatus, 6> kAllStatuses{{
    TaskStatus::Pending,
    TaskStatus::InProgress,
    TaskStatus::Blocked,
    TaskStatus::Completed,
    TaskStatus::Failed,
    TaskStatus::Cancelled,
}};

// ---------------------------------------------------------------------------
// Двойник Repository: separate счётчики get/save/remove, запись всех сохранённых
// Task, возможность взвести StorageError на get или на save (STRATA Level A,
// двойник 1). saveAttempts считается до броска — «ровно одна попытка записи»
// наблюдаема (STRATA T6). reset_counters() вызывается после седа: утверждения
// измеряют дельту, созданную только вызовами Task Management.
// ---------------------------------------------------------------------------

class CountingFaultRepository final : public adr::repo::TaskRepository {
public:
    void save(const Task& task) override
    {
        ++save_attempts;
        if (fail_on_save) {
            throw adr::repo::StorageError("injected save failure");
        }
        // insert_or_assign — без конструкции по умолчанию (у Task её нет); тот же
        // приём, что использует InMemoryTaskRepository (ADR-CONTRACT-001 §6.2).
        storage.insert_or_assign(task.id(), task);
        ++save_committed;
    }

    [[nodiscard]] std::optional<Task> get(const std::string& id) const override
    {
        ++get_calls;
        if (fail_on_get) {
            throw adr::repo::StorageError("injected get failure");
        }
        auto it = storage.find(id);
        if (it == storage.end()) {
            return std::nullopt;
        }
        return it->second; // копия — как у настоящего адаптера
    }

    [[nodiscard]] bool remove(const std::string& id) override
    {
        ++remove_calls;
        return storage.erase(id) > 0;
    }

    // Тест-хелперы.
    void reset_counters() noexcept
    {
        get_calls = 0;
        save_attempts = 0;
        save_committed = 0;
        remove_calls = 0;
    }

    [[nodiscard]] bool has(const std::string& id) const
    {
        return storage.contains(id);
    }

    [[nodiscard]] const Task* stored(const std::string& id) const
    {
        auto it = storage.find(id);
        return it == storage.end() ? nullptr : &it->second;
    }

    // get_calls — mutable: интерфейс объявляет get() const, а счётчик должен
    // расти и в константном контексте (тест-локальный двойник, не код реализации).
    mutable int get_calls = 0;
    int save_attempts = 0;
    int save_committed = 0;
    int remove_calls = 0;
    bool fail_on_get = false;
    bool fail_on_save = false;

private:
    std::map<std::string, Task> storage;
};

// Сид с фиксированными метками (reconstitute — фабрика состояния; сам TM её
// не экспонирует, см. T9).
Task seed_task(std::string id, TaskStatus status)
{
    return Task::reconstitute(std::move(id), "seed", status,
                              at_us(1'000'000), at_us(1'500'000));
}

// Сид с фиксированными метками + сброс счётчиков: утверждения измеряют
// дельту, созданную только вызовами Task Management.
CountingFaultRepository seeded(std::string id, TaskStatus status)
{
    CountingFaultRepository repo;
    repo.save(seed_task(std::move(id), status));
    repo.reset_counters();
    return repo;
}

bool same_fields(const Task& a, const Task& b)
{
    return a.id() == b.id() && a.description() == b.description() &&
           a.status() == b.status() && a.createdAt() == b.createdAt() &&
           a.modifiedAt() == b.modifiedAt();
}

// ---------------------------------------------------------------------------
// T1 — матрица переходов: все 36 пар (from, to). Оракул — собственная
// transitionTo сущности Domain (C3 §4.3, §10).
// ---------------------------------------------------------------------------

void test_t1_transition_matrix()
{
    for (TaskStatus from : kAllStatuses) {
        for (TaskStatus to : kAllStatuses) {
            CountingFaultRepository repo = seeded("T1", from);
            TaskManagement tm(repo);

            // Оракул: домен на идентичном сиде.
            Task oracle = seed_task("T1", from);
            const bool allowed = oracle.transitionTo(to);

            const TransitionResult r = tm.Transition("T1", to);
            if (allowed) {
                TM_CHECK(r.kind == TransitionResult::Kind::Applied);
                // F-1: ровно одна запись — включая переход в то же состояние.
                TM_CHECK(repo.save_attempts == 1);
                TM_CHECK(repo.get_calls == 1);
                const Task* stored = repo.stored("T1");
                const Task* returned =
                    r.task.has_value() ? &*r.task : nullptr;
                TM_CHECK(returned != nullptr); // Applied несёт Task (C3 §4.4)
                TM_CHECK(stored != nullptr);
                if (stored && returned) {
                    TM_CHECK(same_fields(*stored, *returned));
                    if (from == to) {
                        // F-1: modifiedAt точно не изменён (Domain no-op).
                        TM_CHECK(stored->modifiedAt() == at_us(1'500'000));
                    } else {
                        // K0: только относительное утверждение (Domain
                        // modifiedAt = max(old, now)); значения wall-clock
                        // не предполагаются.
                        TM_CHECK(stored->modifiedAt() >= at_us(1'500'000));
                    }
                }
            } else {
                TM_CHECK(r.kind == TransitionResult::Kind::NotPermitted);
                // NotPermitted: ноль записей (F-5).
                TM_CHECK(repo.save_attempts == 0);
                TM_CHECK(repo.get_calls == 1);
                // Полезная нагрузка (C3 §4.3).
                TM_CHECK(r.currentStatus == from);
                TM_CHECK(r.proposedNextStatus == to);
                const Task* stored = repo.stored("T1");
                TM_CHECK(stored != nullptr);
                if (stored) {
                    TM_CHECK(stored->status() == from);
                    TM_CHECK(stored->modifiedAt() == at_us(1'500'000));
                }
            }
        }
    }
}

// ---------------------------------------------------------------------------
// T2 — дисциплина учёта записей: все исходы F-5; чтения и записи утверждаются
// отдельно.
// ---------------------------------------------------------------------------

void test_t2_write_count_discipline()
{
    // Create → Created: 1 чтение (проверка существования), 1 запись.
    {
        CountingFaultRepository repo;
        TaskManagement tm(repo);
        const CreateResult r = tm.Create("T2a", "desc");
        TM_CHECK(r.kind == CreateResult::Kind::Created);
        TM_CHECK(repo.get_calls == 1);
        TM_CHECK(repo.save_attempts == 1);
    }
    // Create → Conflict: 1 чтение, 0 записей.
    {
        CountingFaultRepository repo = seeded("T2b", TaskStatus::Pending);
        TaskManagement tm(repo);
        const CreateResult r = tm.Create("T2b", "desc");
        TM_CHECK(r.kind == CreateResult::Kind::Conflict);
        TM_CHECK(repo.get_calls == 1);
        TM_CHECK(repo.save_attempts == 0);
    }
    // Get → Found / NotFound: 1 чтение, 0 записей.
    {
        CountingFaultRepository repo = seeded("T2c", TaskStatus::Pending);
        TaskManagement tm(repo);
        const GetResult found = tm.Get("T2c");
        TM_CHECK(found.kind == GetResult::Kind::Found);
        const GetResult missing = tm.Get("T2-none");
        TM_CHECK(missing.kind == GetResult::Kind::NotFound);
        TM_CHECK(repo.get_calls == 2);
        TM_CHECK(repo.save_attempts == 0);
    }
    // Transition → Applied: 1 чтение, 1 запись; NotPermitted / NotFound:
    // 1 чтение, 0 записей.
    {
        CountingFaultRepository repo = seeded("T2d", TaskStatus::Pending);
        TaskManagement tm(repo);
        const TransitionResult applied =
            tm.Transition("T2d", TaskStatus::InProgress);
        TM_CHECK(applied.kind == TransitionResult::Kind::Applied);
        const TransitionResult not_permitted =
            tm.Transition("T2d", TaskStatus::Pending); // из InProgress в Pending нельзя
        TM_CHECK(not_permitted.kind == TransitionResult::Kind::NotPermitted);
        const TransitionResult not_found =
            tm.Transition("T2-none", TaskStatus::Pending);
        TM_CHECK(not_found.kind == TransitionResult::Kind::NotFound);
        TM_CHECK(repo.get_calls == 3);
        TM_CHECK(repo.save_attempts == 1); // только Applied
    }
    // Ни одна операция не вызывает remove (C3 §11: удаление вне поверхности v1).
    {
        CountingFaultRepository repo;
        TaskManagement tm(repo);
        tm.Create("T2e", "desc");
        tm.Get("T2e");
        tm.Transition("T2e", TaskStatus::InProgress);
        TM_CHECK(repo.remove_calls == 0);
    }
}

// ---------------------------------------------------------------------------
// T3 — Create: Created → Pending, createdAt == modifiedAt (точное равенство,
// task.cpp); Conflict → 0 записей, существующая запись идентична во всех
// полях, результат несёт копию существующей.
// ---------------------------------------------------------------------------

void test_t3_create()
{
    CountingFaultRepository repo;
    TaskManagement tm(repo);

    const CreateResult created = tm.Create("T3", "first");
    TM_CHECK(created.kind == CreateResult::Kind::Created);
    TM_CHECK(created.task.status() == TaskStatus::Pending);
    // Точное равенство меток при создании (K0: task.cpp:39–40).
    TM_CHECK(created.task.createdAt() == created.task.modifiedAt());
    TM_CHECK(repo.save_attempts == 1);

    // Существующая Task не перезаписывается (C3 §4.1).
    const Task before = *repo.stored("T3");
    const CreateResult conflict = tm.Create("T3", "overwrite attempt");
    TM_CHECK(conflict.kind == CreateResult::Kind::Conflict);
    TM_CHECK(repo.save_attempts == 1); // ни второй записи
    const Task* after = repo.stored("T3");
    TM_CHECK(after != nullptr);
    if (after) {
        TM_CHECK(same_fields(before, *after)); // идентична во всех полях
    }
    // Результат Conflict несёт копию существующей записи (C3 §4.4).
    TM_CHECK(same_fields(conflict.task, before));
}

// ---------------------------------------------------------------------------
// T4 — семантика копии Get: мутация возвращённой копии не меняет сохранённое
// состояние (C3 §4.2, §13).
// ---------------------------------------------------------------------------

void test_t4_get_copy_semantics()
{
    CountingFaultRepository repo = seeded("T4", TaskStatus::Pending);
    TaskManagement tm(repo);

    // Не const: мутация копии выполняется через неконстантную transitionTo.
    GetResult first = tm.Get("T4");
    TM_CHECK(first.kind == GetResult::Kind::Found);
    TM_CHECK(first.task.has_value());
    if (first.task) {
        // Мутация копии через собственную transitionTo сущности Domain.
        first.task->transitionTo(TaskStatus::InProgress);
    }

    const GetResult second = tm.Get("T4");
    TM_CHECK(second.kind == GetResult::Kind::Found);
    if (second.task) {
        // Сохранённое состояние не изменилось.
        TM_CHECK(second.task->status() == TaskStatus::Pending);
    }
    // Get никогда не пишет.
    TM_CHECK(repo.save_attempts == 0);

    const GetResult missing = tm.Get("T4-none");
    TM_CHECK(missing.kind == GetResult::Kind::NotFound);
    TM_CHECK(!missing.task.has_value());
}

// ---------------------------------------------------------------------------
// T5 — отклонение предусловий (C3 §5.1, §6.3 категория 1).
// ---------------------------------------------------------------------------

void test_t5_precondition_rejection()
{
    CountingFaultRepository repo;
    TaskManagement tm(repo);

    // Пустой / whitespace-only id — на каждой операции: invalid_argument и
    // НУЛЕВОЕ обращение к Repository (контрактное требование §5.1).
    const std::array<std::string, 2> bad_ids{{"", "   "}};
    for (const std::string& bad : bad_ids) {
        bool threw = false;
        try {
            tm.Create(bad, "desc");
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        TM_CHECK(threw);

        threw = false;
        try {
            tm.Get(bad);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        TM_CHECK(threw);

        threw = false;
        try {
            tm.Transition(bad, TaskStatus::InProgress);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        TM_CHECK(threw);
    }

    // Невалидный description на Create — то же (C3 §5.1, §7.1: «invalid
    // id/description is rejected before any Repository access»).
    const std::array<std::string, 2> bad_descs{{"", "  "}};
    for (const std::string& bad : bad_descs) {
        bool threw = false;
        try {
            tm.Create("T5-desc", bad);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        TM_CHECK(threw);
    }

    // Контрактное требование: ноль обращений к Repository на всех отказах
    // выше (невалидный id — §5.1 «before any Repository access»; невалидный
    // description — §7.1).
    TM_CHECK(repo.get_calls == 0);
    TM_CHECK(repo.save_attempts == 0);
    TM_CHECK(repo.remove_calls == 0);

    // Невалидный proposedNextStatus (C3 §6.3 категория 1; STRATA D4/F-3
    // Reading A): invalid_argument НЕЗАВИСИМО от существования Task.
    CountingFaultRepository repo2 = seeded("T5", TaskStatus::Pending);
    TaskManagement tm2(repo2);
    const std::array<TaskStatus, 3> bad_statuses{{
        static_cast<TaskStatus>(99),
        static_cast<TaskStatus>(6),
        static_cast<TaskStatus>(-1),
    }};
    for (TaskStatus bad : bad_statuses) {
        // На существующей Task.
        bool threw = false;
        try {
            tm2.Transition("T5", bad);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        TM_CHECK(threw);
        // На отсутствующей Task — Reading A: исключение, а не NotFound.
        threw = false;
        try {
            tm2.Transition("T5-absent", bad);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        TM_CHECK(threw);
    }

    // Контрактное требование: ноль записей (§6.3 категория 1, §7.1);
    // сохранённое состояние не изменилось.
    TM_CHECK(repo2.save_attempts == 0);
    const Task* stored = repo2.stored("T5");
    TM_CHECK(stored != nullptr);
    if (stored) {
        TM_CHECK(stored->status() == TaskStatus::Pending);
    }
    // Ноль чтений — свойство уровня дизайна (STRATA F-2: ранняя валидация
    // перед любым обращением к Repository), а не контрактное требование:
    // контракт требует только отказа до записи. Утверждается как
    // дизайн-проверка реализации.
    TM_CHECK(repo2.get_calls == 0);
}

// ---------------------------------------------------------------------------
// T6 — таксономия ошибок (C3 §6.3): StorageError propagates; категории
// различимы; инфраструктурный отказ никогда не выдаётся как нормальный исход.
// ---------------------------------------------------------------------------

void test_t6_error_taxonomy()
{
    // Отказ чтения: StorageError propagates, 0 записей, состояние не изменилось.
    {
        CountingFaultRepository repo;
        TaskManagement tm(repo);
        repo.fail_on_get = true;

        bool threw_storage = false;
        try {
            tm.Create("T6", "desc");
        } catch (const adr::repo::StorageError&) {
            threw_storage = true;
        } catch (...) {
        }
        TM_CHECK(threw_storage); // категория 2 (StorageError), не 1 (invalid_argument)
        TM_CHECK(repo.save_attempts == 0);
        TM_CHECK(!repo.has("T6"));

        threw_storage = false;
        try {
            tm.Get("T6");
        } catch (const adr::repo::StorageError&) {
            threw_storage = true;
        } catch (...) {
        }
        TM_CHECK(threw_storage);

        threw_storage = false;
        try {
            tm.Transition("T6", TaskStatus::InProgress);
        } catch (const adr::repo::StorageError&) {
            threw_storage = true;
        } catch (...) {
        }
        TM_CHECK(threw_storage);
        TM_CHECK(repo.save_attempts == 0);
    }
    // Отказ записи: StorageError propagates после РОВНО ОДНОЙ попытки save —
    // TM не повторяет и не перезаписывает (C3 §7.6: без retry).
    {
        CountingFaultRepository repo = seeded("T6w", TaskStatus::Pending);
        TaskManagement tm(repo);
        repo.fail_on_save = true;

        bool threw_storage = false;
        try {
            tm.Transition("T6w", TaskStatus::InProgress);
        } catch (const adr::repo::StorageError&) {
            threw_storage = true;
        } catch (...) {
        }
        TM_CHECK(threw_storage);
        TM_CHECK(repo.save_attempts == 1); // ровно одна попытка, без повтора
        TM_CHECK(repo.save_committed == 0);
        const Task* stored = repo.stored("T6w");
        TM_CHECK(stored != nullptr);
        if (stored) {
            // Состояние не изменилось (поведение TM: пропагация без повтора;
            // сохранность при отказе записи — свойство Repository, см. T7).
            TM_CHECK(stored->status() == TaskStatus::Pending);
        }
    }
    // Разделение категорий: invalid_argument ≠ StorageError ≠ нормальный исход.
    {
        CountingFaultRepository repo;
        TaskManagement tm(repo);

        bool is_invalid_arg = false;
        try {
            tm.Get("");
        } catch (const std::invalid_argument&) {
            is_invalid_arg = true;
        } catch (...) {
        }
        TM_CHECK(is_invalid_arg);

        repo.fail_on_get = true;
        bool is_storage = false;
        try {
            tm.Get("x");
        } catch (const adr::repo::StorageError&) {
            is_storage = true;
        } catch (...) {
        }
        TM_CHECK(is_storage);
        // NotPermitted — нормальный исход, никогда не исключение (C3 §6.1):
        // покрыто T1. Инфраструктурный отказ никогда не выдаётся как Applied
        // (C3 §6.3): покрыто этим блоком — операция бросает, а не возвращает
        // результат.
    }
}

// ---------------------------------------------------------------------------
// T7 — дисциплина фаз exception safety (C3 §7.1): утверждаются только
// фазово-квалифицированные гарантии.
//
// ЗАПИСАННОЕ ОГРАНИЧЕНИЕ (STRATA T7): свойство «при отказе записи предыдущее
// состояние полностью сохранено» — свойство Repository (ADR-CONTRACT-001
// §6.2/§6.3) и проверяется только по источнику; двойник демонстрирует
// поведение TM (пропагация, ровно одна попытка), а не сохранность адаптера.
// Ни один тест не заявляет strong guarantee как проверенное во время выполнения.
// ---------------------------------------------------------------------------

void test_t7_exception_safety_phases()
{
    // Фаза «до записи»: отказ валидации и отказ чтения — ни одной записи,
    // состояние не изменилось.
    {
        CountingFaultRepository repo = seeded("T7", TaskStatus::Pending);
        TaskManagement tm(repo);

        // Отказ валидации — до чтения (§5.1: before any Repository access).
        bool threw = false;
        try {
            tm.Transition("", TaskStatus::InProgress);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        TM_CHECK(threw);
        TM_CHECK(repo.get_calls == 0);
        TM_CHECK(repo.save_attempts == 0);

        // Отказ чтения — до записи.
        repo.fail_on_get = true;
        threw = false;
        try {
            tm.Transition("T7", TaskStatus::InProgress);
        } catch (const adr::repo::StorageError&) {
            threw = true;
        }
        TM_CHECK(threw);
        TM_CHECK(repo.save_attempts == 0);
        const Task* stored = repo.stored("T7");
        TM_CHECK(stored != nullptr);
        if (stored) {
            TM_CHECK(stored->status() == TaskStatus::Pending);
        }
    }
    // Фаза «во время записи»: ровно одна попытка, исключение propagates.
    {
        CountingFaultRepository repo;
        TaskManagement tm(repo);
        repo.fail_on_save = true;

        bool threw = false;
        try {
            tm.Create("T7-new", "desc"); // запись отказывает
        } catch (const adr::repo::StorageError&) {
            threw = true;
        }
        TM_CHECK(threw);
        TM_CHECK(repo.save_attempts == 1); // ровно одна попытка
        TM_CHECK(!repo.has("T7-new"));     // ничего не записано
    }
}

// ---------------------------------------------------------------------------
// T8 — детерминизм (K0): во всём наборе используются только утверждения
// точного равенства и отношения для меток времени; набор воспроизводим
// от запуска к запуску (проверяется повторным прогоном ctest).
// ---------------------------------------------------------------------------

void test_t8_determinism()
{
    // T8 не имеет отдельной проверки во время выполнения: дисциплина утверждений уже
    // закодирована в T1/T3 (точное равенство createdAt == modifiedAt;
    // точное равенство modifiedAt при same-state; отношение >= при applied).
    // Здесь фиксируется дополнительное точное утверждение K0: сохранённый
    // экземпляр несёт равные метки создания.
    CountingFaultRepository repo;
    TaskManagement tm(repo);
    const CreateResult a = tm.Create("T8", "desc");
    TM_CHECK(a.task.createdAt() == a.task.modifiedAt());
    const Task* stored = repo.stored("T8");
    TM_CHECK(stored != nullptr);
    if (stored) {
        TM_CHECK(stored->createdAt() == stored->modifiedAt());
    }
}

// ---------------------------------------------------------------------------
// T9 — структурная инспекция (C3 §2.3, §5.2, §13): отсутствие публичных
// save/remove/reconstitute-путей и приёма Task от вызывающей стороны.
// Метод (STRATA T9): review заголовка + compile-time usage probes в этом TU.
// ---------------------------------------------------------------------------

template <class T, class = void>
struct has_member_save : std::false_type {};
template <class T>
struct has_member_save<T, std::void_t<decltype(std::declval<T&>().save(
                               std::declval<const Task&>()))>> : std::true_type {};

template <class T, class = void>
struct has_member_remove : std::false_type {};
template <class T>
struct has_member_remove<T, std::void_t<decltype(std::declval<T&>().remove(
                               std::string{}))>> : std::true_type {};

template <class T, class = void>
struct has_static_reconstitute : std::false_type {};
template <class T>
struct has_static_reconstitute<T, std::void_t<decltype(T::reconstitute(
    std::string{}, std::string{}, TaskStatus::Pending,
    std::declval<TimePoint>(), std::declval<TimePoint>()))>> : std::true_type {};

void test_t9_structural_probes()
{
    // Публичный API не содержит сырых путей записи/удаления/восстановления.
    static_assert(!has_member_save<TaskManagement>::value,
                  "TaskManagement must not expose save (C3 §2.3)");
    static_assert(!has_member_remove<TaskManagement>::value,
                  "TaskManagement must not expose remove (C3 §11)");
    static_assert(!has_static_reconstitute<TaskManagement>::value,
                  "TaskManagement must not expose reconstitute (C3 §3)");

    // Ни одна операция не принимает Task от вызывающей стороны (C3 §2.3, §13).
    static_assert(!std::is_invocable_v<decltype(&TaskManagement::Create),
                                       TaskManagement&, std::string, Task>,
                  "Create must not accept a caller Task");
    static_assert(!std::is_invocable_v<decltype(&TaskManagement::Get),
                                       TaskManagement&, Task>,
                  "Get must not accept a caller Task");
    static_assert(!std::is_invocable_v<decltype(&TaskManagement::Transition),
                                       TaskManagement&, std::string, Task>,
                  "Transition must not accept a caller Task");

    // Форма типов результатов — ровно RT-1 (STRATA D2).
    static_assert(std::is_same_v<decltype(CreateResult::task), Task>);
    static_assert(std::is_same_v<decltype(GetResult::task), std::optional<Task>>);
    static_assert(std::is_same_v<decltype(TransitionResult::task), std::optional<Task>>);
    static_assert(std::is_same_v<decltype(TransitionResult::currentStatus), TaskStatus>);
    static_assert(std::is_same_v<decltype(TransitionResult::proposedNextStatus), TaskStatus>);

    // Compile-time usage probe: конструкция и вызов всех трёх операций с
    // контрактными аргументами (строки + TaskStatus) — компилируется только
    // при ожидаемой форме публичного API.
    CountingFaultRepository repo;
    TaskManagement tm(repo);
    (void)tm.Create("T9", "desc");
    (void)tm.Get("T9");
    (void)tm.Transition("T9", TaskStatus::InProgress);

    // Рекомендательной поверхности нет (C3 §5.2 п.5, §10): публичный API —
    // только три операции; инспекция заголовка подтверждает отсутствие
    // advisory/recommendation/ranking-членов (записано в отчёте задачи).
}

// ---------------------------------------------------------------------------
// Smoke: настоящий InMemoryTaskRepository — Create → Transition → Get
// round-trip (STRATA Level A, двойник 2: fake — не единственная основа).
// ---------------------------------------------------------------------------

void test_in_memory_smoke()
{
    adr::repo::InMemoryTaskRepository repo;
    TaskManagement tm(repo);

    const CreateResult created = tm.Create("smoke", "round trip");
    TM_CHECK(created.kind == CreateResult::Kind::Created);

    const TransitionResult moved = tm.Transition("smoke", TaskStatus::InProgress);
    TM_CHECK(moved.kind == TransitionResult::Kind::Applied);

    const GetResult got = tm.Get("smoke");
    TM_CHECK(got.kind == GetResult::Kind::Found);
    if (got.task) {
        TM_CHECK(got.task->status() == TaskStatus::InProgress);
        TM_CHECK(got.task->id() == "smoke");
    }
}

} // namespace

int main()
{
    const int failures_before = g_failures;

    test_t1_transition_matrix();
    test_t2_write_count_discipline();
    test_t3_create();
    test_t4_get_copy_semantics();
    test_t5_precondition_rejection();
    test_t6_error_taxonomy();
    test_t7_exception_safety_phases();
    test_t8_determinism();
    test_t9_structural_probes();
    test_in_memory_smoke();

    const int failures = g_failures - failures_before;
    if (failures == 0) {
        std::cout << "task management contract tests passed ("
                  << g_checks << " checks)\n";
        return 0;
    }
    std::cout << "task management contract tests FAILED: " << failures << "/"
              << g_checks << "\n";
    return 1;
}
