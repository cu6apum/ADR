#pragma once

#include "repo/task_repository.hpp"

#include <optional>
#include <string>
#include <unordered_map>

namespace adr::repo {

// Минимальная реализация TaskRepository в памяти.
//
//   - ключ   — Task::id();
//   - значение — Task (копия);
//   - save() — вставка или замена по ключу (upsert);
//   - get() — возвращает копию или std::nullopt;
//   - remove() — удаляет по ключу, сообщает результат.
//
// Многопоточность не обеспечена (один процесс, первый этап). Никаких
// SQLite/JSON/сетевых зависимостей и ORM.
class InMemoryTaskRepository : public TaskRepository {
public:
    void save(const adr::core::Task& task) override;

    [[nodiscard]] std::optional<adr::core::Task>
    get(const std::string& id) const override;

    bool remove(const std::string& id) override;

private:
    std::unordered_map<std::string, adr::core::Task> tasks_;
};

} // namespace adr::repo
