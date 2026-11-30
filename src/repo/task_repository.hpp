#pragma once

#include "core/task.hpp"

#include <exception>
#include <optional>
#include <string>
#include <utility>

namespace adr::repo {

// Базовая ошибка репозитория. Ошибки инфраструктуры, которые конкретные
// реализации (например, SQLite) нормализуют, вынося их за пределы адаптера,
// наследуют этот тип — поэтому вызывающий может ловить их как общую ошибку
// репозитория. Это не утверждение о том, что любой тип исключения наследует
// этот тип. Отсутствие записи по ID не считается ошибкой: get() возвращает
// std::nullopt.

class RepositoryError : public std::exception {
public:
    explicit RepositoryError(std::string message)
        : message_{std::move(message)} {}

    [[nodiscard]] const char* what() const noexcept override
    {
        return message_.c_str();
    }

private:
    std::string message_;
};

// Ошибка инфраструктуры/хранения (открытие/закрытие хранилища, диск и т.п.).
// Конкретные реализации (SQLite) мапят свои внутренние ошибки сюда, не
// вынося их типы за пределы адаптера.
class StorageError : public RepositoryError {
public:
    explicit StorageError(std::string message)
        : RepositoryError{std::move(message)} {}
};

// Контракт репозитора задач. Зависит только от домена (adr::core::Task),
// но не от конкретного хранилища: InMemory и (в будущем) SQLite обязаны
// проходить один и тот же общий тестовый контракт.
//
// Репозиторий — "глупое" хранилище целых Task: он не знает и не меняет
// детали хранения и не предоставляет доступа к отдельным полям задачи.
class TaskRepository {
public:
    virtual ~TaskRepository() = default;

    // Сохранить задачу по её ID (вставка или замена — upsert). Последнее
    // сохранение с тем же ID заменяет предыдущее состояние. Репозиторий не
    // создаёт и не изменяет временные метки самостоятельно.
    virtual void save(const adr::core::Task& task) = 0;

    // Прочитать задачу по ID. Возвращает std::nullopt, если задачи нет.
    // Никогда не бросает из-за отсутствия записи.
    [[nodiscard]] virtual std::optional<adr::core::Task>
    get(const std::string& id) const = 0;

    // Удалить задачу по ID. Возвращает true, если задача существовала и была
    // удалена; false — если её не было.
    [[nodiscard]] virtual bool remove(const std::string& id) = 0;
};

} // namespace adr::repo
