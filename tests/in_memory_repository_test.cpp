// Прогон общего тестового контракта над InMemory-реализацией.
//
// Собственные для InMemory проверки (их минимум)都在这里: объект живёт в
// памяти и умирает с репозитором — это не часть общего контракта (общий
// контракт не проверяет устойчивость к перезапуску, этодело SQLite-теста).

#include "repo/in_memory_task_repository.hpp"
#include "repository_contract.hpp"

#include <iostream>

int main()
{
    adr::repo::InMemoryTaskRepository repo;

    // Два последовательных запуска контракта в одном процессе. Глобальные
    // счётчики g_checks / g_failures накапливаются между запусками, поэтому
    // каждый запуск должен отчитываться только за свои проверки. Это
    // демонстрирует, что run_repository_contract возвращает дельту текущего
    // запуска, а не накопленное глобальное значение.
    int prev_checks = 0;
    for (int run = 1; run <= 2; ++run) {
        const int failures =
            adr::repo::testing::run_repository_contract(repo);
        const int checks = adr::repo::testing::g_checks - prev_checks;
        prev_checks = adr::repo::testing::g_checks;

        std::cout << "run " << run << ": " << (checks - failures) << "/"
                  << checks << " contract checks passed\n";
        if (failures > 0) {
            std::cerr << "run " << run << ": " << failures
                      << " check(s) FAILED\n";
            return 1;
        }
    }

    // Extra: InMemory has no timestamp-range bound, so it accepts and
    // round-trips Task::TimePoint::min()/max() that the SQLite adapter rejects
    // as outside R. This documents the R-boundary divergence from the InMemory
    // side. These values are outside the common range R, so this is an
    // InMemory-specific check, deliberately NOT part of the shared contract.
    {
        const adr::core::Task::TimePoint tmin = adr::core::Task::TimePoint::min();
        const adr::core::Task::TimePoint tmax = adr::core::Task::TimePoint::max();
        bool minok = true, maxok = true;
        try {
            repo.save(adr::core::Task("IM-MIN", "min boundary",
                                       tmin, tmin));
            repo.save(adr::core::Task("IM-MAX", "max boundary",
                                       tmax, tmax));
            auto gm = repo.get("IM-MIN");
            auto gx = repo.get("IM-MAX");
            minok = (bool)gm && gm->createdAt() == tmin &&
                    gm->modifiedAt() == tmin;
            maxok = (bool)gx && gx->createdAt() == tmax &&
                    gx->modifiedAt() == tmax;
        } catch (const std::exception& e) {
            std::cerr << "InMemory min/max unexpectedly threw: " << e.what()
                      << "\n";
            minok = maxok = false;
        }
        if (!(minok && maxok)) {
            std::cerr << "InMemory min/max round-trip FAILED\n";
            return 1;
        }
        std::cout << "InMemory accepts/round-trips TimePoint::min()/max()\n";
    }

    std::cout << "repository contract passed on every run\n";
    return 0;
}
