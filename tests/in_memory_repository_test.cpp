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

    std::cout << "repository contract passed on every run\n";
    return 0;
}
