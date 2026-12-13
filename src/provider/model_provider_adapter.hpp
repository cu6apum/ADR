#pragma once

// ADR-CONTRACT-004 — интерфейс Model Provider Adapter (Tier 2, Approved).
// Публичная граница компонента adr_provider_adapter: одна синхронная
// single-shot отправка (submit) одному настроенному внешнему провайдеру и
// захват ответа как текста, opaque-to-ADR (C4 §1.1, §3.1).
//
// Граница по владению (C4 §2.2): адаптер владеет сборкой запроса,
// транспортом и захватом ответа. Он не знает, что такое Task (нет
// зависимости от adr_core, репозитория, Task Management), ничего не
// персистит (C4 §6.1 — персистентность принадлежит Result Store,
// ADR-CONTRACT-005), не выполняет retry (C4 §6.4), не предоставляет
// timeout/cancellation/streaming/async (C4 §2.3, §6.7) и не оценивает
// качество ответа (C4 §2.3).
//
// Транспортная реализация (конкретный клиент провайдера) — приватная
// деталь .cpp (PImpl): публичный заголовок не экспонирует ни HTTP-, ни
// провайдер-специфичных типов (записанная граница: PRIVATE — concrete
// provider client only; паттерн SQLite::SQLite3, private to adr_sqlite_repo).

#include <memory>
#include <optional>
#include <string>

namespace adr::provider {

// Конфигурация одного провайдера (C4 §3.2): endpoint, модель, идентичность
// провайдера и опциональные учётные данные. Поставляются авторизованным
// потребителем при конструировании; невалидная конфигурация отклоняется
// при конструировании (C4 §5.1, категория 1).
struct ProviderConfig {
    // Базовый URL провайдера (схема http:// или https://).
    std::string endpoint;
    // Имя модели на стороне провайдера.
    std::string model;
    // Идентичность настроенного провайдера. Записывается в результаты из
    // конфигурации, а не из метаданных ответа провайдера (C4 §3.1).
    std::string provider_identity;
    // Опциональный токен (схема Bearer). Никогда не логируется и не попадает в
    // возвращаемые данные.
    std::optional<std::string> api_token;
};

// Отправляемая работа (C4 §3.1): work statement — обязательный текст;
// caller context — опциональный текст, транспортируемый как есть, без
// валидации (C4 §3.1). Адаптер не знает, что такое Task: он принимает и
// возвращает текст (C4 §2.3).
struct ProviderRequest {
    std::string work_statement;                   // non-empty, not solely whitespace
    std::optional<std::string> caller_context;    // transported as given
};

// Исход submit (C4 §3.1, §5.2). Имена Kind дословно повторяют словарь
// контракта; паттерн «одна структура исходов на операцию» — RT-1.
// Succeeded — единственный исход, образующий успешное завершение;
// исход о неудаче никогда не сообщается как Succeeded (C4 §3.1, §4.3).
struct SubmitResult {
    enum class Kind { Succeeded, ProviderError, ProviderUnavailable };
    Kind kind;
    // Присутствует только при Succeeded: ответ провайдера как получен,
    // без семантической трансформации (C4 §4.3).
    std::optional<std::string> response_text;
    // Присутствует только при ProviderError и только когда провайдер
    // вернул детализацию ошибки (C4 §3.1).
    std::optional<std::string> error_detail;
    // Записывается из конфигурации при Succeeded и ProviderError (провайдер
    // ответил, поэтому его идентичность известна); при ProviderUnavailable
    // ответ не получен, идентичность может не записываться (C4 §3.1).
    std::optional<std::string> provider_identity;
};

// Контролируемая граница Model Provider Adapter (C4 §1, §2). Единственная
// публичная операция — Submit. Конкретный клиент провайдера — внутренняя
// зависимость, потребителю не экспонируется.
class ModelProviderAdapter {
public:
    // Невалидная конфигурация отклоняется при конструировании
    // (std::invalid_argument, категория 1 — C4 §3.2, §5.1): сконструированный
    // объект обладает рабочей конфигурацией.
    explicit ModelProviderAdapter(const ProviderConfig& config);
    ~ModelProviderAdapter();

    // Копирование и перемещение запрещены: объект владеет внутренней
    // транспортной реализацией (паттерн SQLiteTaskRepository).
    ModelProviderAdapter(const ModelProviderAdapter&) = delete;
    ModelProviderAdapter& operator=(const ModelProviderAdapter&) = delete;
    ModelProviderAdapter(ModelProviderAdapter&&) = delete;
    ModelProviderAdapter& operator=(ModelProviderAdapter&&) = delete;

    // C4 §3.1: одна синхронная single-shot отправка. Невалидный work
    // statement отклоняется std::invalid_argument ДО любой попытки
    // транспорта (C4 §4.1, §5.1). Каждый вызов выполняет не более одной
    // попытки вызова; имплицитный retry отсутствует (C4 §4.3, §6.4).
    // Потокобезопасность не гарантируется (C4 §6.8).
    [[nodiscard]] SubmitResult Submit(const ProviderRequest& request);

private:
    // Внутренняя реализация: конкретный клиент провайдера и его
    // транспортные детали остаются внутри .cpp (PImpl).
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace adr::provider
