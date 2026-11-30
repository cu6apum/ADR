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

    const int failures = adr::repo::testing::run_repository_contract(repo);

    const int& checks = adr::repo::testing::g_checks;
    std::cout << "\n" << (checks - failures) << "/" << checks
              << " repository contract checks passed\n";
    if (failures > 0) {
        std::cerr << failures << " check(s) FAILED\n";
        return 1;
    }
    return 0;
}
