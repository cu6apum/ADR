#include "repo/in_memory_task_repository.hpp"

namespace adr::repo {

void InMemoryTaskRepository::save(const adr::core::Task& task)
{
    // upsert по ключу id: если ключ есть — заменяем значение, если нет —
    // вставляем. insert_or_assign не требует default-конструкции Task, в
    // отличие от operator[], и не трогает объект вызывающего.
    tasks_.insert_or_assign(task.id(), task);
}

std::optional<adr::core::Task>
InMemoryTaskRepository::get(const std::string& id) const
{
    const auto it = tasks_.find(id);
    if (it == tasks_.end()) {
        return std::nullopt;
    }
    // Возвращаем копию: у вызывающего нет и не должно быть доступа к
    // внутреннему хранилищу напрямую.
    return it->second;
}

bool InMemoryTaskRepository::remove(const std::string& id)
{
    // erase возвращает число удалённых элементов (0 или 1).
    return tasks_.erase(id) != 0;
}

} // namespace adr::repo
