#pragma once

#include "repo/task_repository.hpp"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace adr::repo {

// SQLite-адаптер для TaskRepository.
//
//   - реализует тот же публичный контракт, что InMemoryTaskRepository
//     (save/get/remove);
//   - владеет соединением с базой и закрывает его при уничтожении;
//   - копирование и перемещение запрещены (один объект — одно соединение);
//   - PImpl: типы и заголовки SQLite остаются внутри .cpp и не появляются в
//     публичном интерфейсе. Здесь объявлен только неполный nested-тип Impl,
//     а конкретный sqlite3* удерживается внутри Impl в .cpp.
class SQLiteTaskRepository : public TaskRepository {
public:
    explicit SQLiteTaskRepository(std::filesystem::path db_path);
    ~SQLiteTaskRepository() override;

    SQLiteTaskRepository(const SQLiteTaskRepository&) = delete;
    SQLiteTaskRepository& operator=(const SQLiteTaskRepository&) = delete;

    SQLiteTaskRepository(SQLiteTaskRepository&&) = delete;
    SQLiteTaskRepository& operator=(SQLiteTaskRepository&&) = delete;

    void save(const adr::core::Task& task) override;

    [[nodiscard]] std::optional<adr::core::Task>
    get(const std::string& id) const override;

    [[nodiscard]] bool remove(const std::string& id) override;

private:
    // Внутренняя реализация. Полное определение находится в
    // sqlite_task_repository.cpp вместе с удержанием sqlite3*. Здесь тип
    // только объявлен (неполный), поэтому заголовок не зависит от SQLite.
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace adr::repo
