#include "model_provider_adapter.hpp"

#include <curl/curl.h>

#include <cctype>
#include <memory>
#include <mutex>
#include <stdexcept>

namespace adr::provider {

namespace {

// ---------------------------------------------------------------------------
// Валидация текста (C4 §3.1, §4.1): текст должен быть непустым и не состоять
// только из пробелов — установленное соглашение ADR о текстовой валидности
// (ADR-CONTRACT-001 §3.4; ADR-CONTRACT-003 §5.1).
// ---------------------------------------------------------------------------

bool isBlank(const std::string& text)
{
    for (const char ch : text) {
        if (std::isspace(static_cast<unsigned char>(ch)) == 0) {
            return false;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Сборка запроса: минимальное экранирование строки JSON. Учётные данные и
// служебные заголовки сюда не попадают; экранируются только управляющие
// символы, кавычка и обратный слэш (валидный UTF-8 транспортируется как есть).
// ---------------------------------------------------------------------------

void appendJsonEscaped(std::string& out, const std::string& text)
{
    for (const char signed_ch : text) {
        const unsigned char ch = static_cast<unsigned char>(signed_ch);
        switch (ch) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (ch < 0x20) {
                    // Прочие управляющие символы — только в виде \u00XX.
                    static constexpr char kHex[] = "0123456789abcdef";
                    out += "\\u00";
                    out += kHex[(ch >> 4) & 0x0F];
                    out += kHex[ch & 0x0F];
                } else {
                    out += static_cast<char>(ch);
                }
        }
    }
}

// ---------------------------------------------------------------------------
// Целевое извлечение строк из ответа провайдера (формат JSON).
//
// Это НЕ универсальный парсер JSON: граница компонента определяет только
// форму ответа провайдера, совместимого с OpenAI (transport necessity — C4
// §3.1 «no re-encoding beyond transport necessity»). Извлекаются:
//   - успешный ответ: choices[0].message.content — поиск ключей идёт
//     последовательно ("choices" → "message" → "content"); литеральный
//     поиск "\"content\"" не совпадает с "reasoning_content" (перед
//     content стоит '_', а не кавычка);
//   - ответ об ошибке: error.message — поиск "error" → "message".
// При любой несогласованности формы возвращается nullopt; вызывающая
// сторона сообщает исход как есть, без тихой трансформации (C4 §5.2).
// ---------------------------------------------------------------------------

bool decodeHexDigit(char ch, unsigned int& value)
{
    if (ch >= '0' && ch <= '9') { value = static_cast<unsigned int>(ch - '0'); return true; }
    if (ch >= 'a' && ch <= 'f') { value = static_cast<unsigned int>(ch - 'a' + 10); return true; }
    if (ch >= 'A' && ch <= 'F') { value = static_cast<unsigned int>(ch - 'A' + 10); return true; }
    return false;
}

void appendUtf8(std::string& out, unsigned int code_point)
{
    if (code_point < 0x80) {
        out += static_cast<char>(code_point);
    } else if (code_point < 0x800) {
        out += static_cast<char>(0xC0 | (code_point >> 6));
        out += static_cast<char>(0x80 | (code_point & 0x3F));
    } else if (code_point < 0x10000) {
        out += static_cast<char>(0xE0 | (code_point >> 12));
        out += static_cast<char>(0x80 | ((code_point >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code_point & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (code_point >> 18));
        out += static_cast<char>(0x80 | ((code_point >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((code_point >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (code_point & 0x3F));
    }
}

// Читает строку JSON; start указывает на открывающую кавычку.
// Возвращает раскодированное значение; при невалидной форме — nullopt.
std::optional<std::string> readJsonString(const std::string& json, std::size_t start)
{
    if (start >= json.size() || json[start] != '"') {
        return std::nullopt;
    }
    std::string out;
    std::size_t i = start + 1;
    while (i < json.size()) {
        const char ch = json[i];
        if (ch == '"') {
            return out;
        }
        if (ch == '\\') {
            ++i;
            if (i >= json.size()) {
                return std::nullopt;
            }
            const char esc = json[i];
            switch (esc) {
                case '"':  out += '"';  break;
                case '\\': out += '\\'; break;
                case '/':  out += '/';  break;
                case 'b':  out += '\b'; break;
                case 'f':  out += '\f'; break;
                case 'n':  out += '\n'; break;
                case 'r':  out += '\r'; break;
                case 't':  out += '\t'; break;
                case 'u': {
                    if (i + 4 >= json.size()) {
                        return std::nullopt;
                    }
                    unsigned int cp = 0;
                    for (std::size_t k = 1; k <= 4; ++k) {
                        unsigned int digit = 0;
                        if (!decodeHexDigit(json[i + k], digit)) {
                            return std::nullopt;
                        }
                        cp = (cp << 4) | digit;
                    }
                    i += 4;
                    // Суррогатная пара (high + low) → один код-поинт.
                    if (cp >= 0xD800 && cp <= 0xDBFF
                        && i + 6 < json.size()
                        && json[i + 1] == '\\' && json[i + 2] == 'u') {
                        unsigned int low = 0;
                        bool ok = true;
                        for (std::size_t k = 1; k <= 4; ++k) {
                            unsigned int digit = 0;
                            if (!decodeHexDigit(json[i + 2 + k], digit)) {
                                ok = false;
                                break;
                            }
                            low = (low << 4) | digit;
                        }
                        if (ok && low >= 0xDC00 && low <= 0xDFFF) {
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                            i += 6;
                        }
                    }
                    appendUtf8(out, cp);
                    break;
                }
                default:
                    // Неизвестный escape — форма не соответствует ожидаемой.
                    return std::nullopt;
            }
            ++i;
        } else {
            out += ch;
            ++i;
        }
    }
    return std::nullopt; // строка не закрыта
}

// Находит ключ "\"key\"" начиная с позиции from, затем двоеточие и
// строковое значение. Возвращает раскодированное значение или nullopt.
std::optional<std::string> findJsonStringValue(const std::string& json,
                                               std::size_t from,
                                               const std::string& key)
{
    const std::string needle = "\"" + key + "\"";
    const std::size_t key_pos = json.find(needle, from);
    if (key_pos == std::string::npos) {
        return std::nullopt;
    }
    std::size_t i = key_pos + needle.size();
    // Пропуск пробелов до ':'.
    while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) {
        ++i;
    }
    if (i >= json.size() || json[i] != ':') {
        return std::nullopt;
    }
    ++i;
    while (i < json.size() && std::isspace(static_cast<unsigned char>(json[i]))) {
        ++i;
    }
    return readJsonString(json, i);
}

// Извлекает текст ответа провайдера (choices[0].message.content).
std::optional<std::string> extractResponseContent(const std::string& body)
{
    const std::size_t choices_pos = body.find("\"choices\"");
    if (choices_pos == std::string::npos) {
        return std::nullopt;
    }
    const std::size_t message_pos = body.find("\"message\"", choices_pos);
    if (message_pos == std::string::npos) {
        return std::nullopt;
    }
    // Ключ "message" найден; значение — объект, ищем "content" после него.
    return findJsonStringValue(body, message_pos + std::string("\"message\"").size(), "content");
}

// Извлекает детализацию ошибки провайдера (error.message).
std::optional<std::string> extractErrorDetail(const std::string& body)
{
    const std::size_t error_pos = body.find("\"error\"");
    if (error_pos == std::string::npos) {
        return std::nullopt;
    }
    return findJsonStringValue(body, error_pos + std::string("\"error\"").size(), "message");
}

// ---------------------------------------------------------------------------
// Транспорт: захват тела ответа колбэком записи libcurl.
// ---------------------------------------------------------------------------

std::size_t writeCallback(char* data, std::size_t size, std::size_t nmemb, void* userdata)
{
    const std::size_t total = size * nmemb;
    try {
        static_cast<std::string*>(userdata)->append(data, total);
    } catch (...) {
        // Исключение не должно покидать границу libcurl (F-1): возврат 0
        // прерывает передачу (CURLE_WRITE_ERROR). Вызывающая сторона
        // разбирает этот исход отдельно — сбой выделения не маскируется ни
        // под успех, ни под транспортную неудачу.
        return 0;
    }
    return total;
}

} // namespace

// ---------------------------------------------------------------------------
// Impl: конфигурация + конкретный клиент провайдера. Транспортные детали
// (libcurl, форма API, совместимого с OpenAI) остаются внутри этой единицы
// трансляции — публичный заголовок их не экспонирует.
// ---------------------------------------------------------------------------

struct ModelProviderAdapter::Impl {
    ProviderConfig config;

    explicit Impl(const ProviderConfig& c) : config(c) {}

    // Нормализует endpoint: убирает завершающий '/', чтобы не получить '//'.
    std::string completionsUrl() const
    {
        std::string url = config.endpoint;
        while (!url.empty() && url.back() == '/') {
            url.pop_back();
        }
        return url + "/chat/completions";
    }

    // Сборка тела запроса (C4 §2.1): work statement обязателен; caller
    // context транспортируется как есть — при наличии он присоединяется к
    // work statement разделителем "\n\n" в том же сообщении пользователя.
    // Форма запроса — частная деталь транспорта, контрактом не фиксируется.
    std::string buildRequestBody(const ProviderRequest& request) const
    {
        std::string content = request.work_statement;
        if (request.caller_context.has_value()) {
            content += "\n\n";
            content += *request.caller_context;
        }
        std::string body;
        body += "{\"model\":\"";
        appendJsonEscaped(body, config.model);
        body += "\",\"messages\":[{\"role\":\"user\",\"content\":\"";
        appendJsonEscaped(body, content);
        body += "\"}],\"stream\":false}";
        return body;
    }

    SubmitResult submit(const ProviderRequest& request)
    {
        // C4 §4.1/§5.1: невалидный work statement отклоняется ДО любой
        // попытки транспорта.
        if (request.work_statement.empty() || isBlank(request.work_statement)) {
            throw std::invalid_argument(
                "work statement must be non-empty and not solely whitespace");
        }

        const std::string body = buildRequestBody(request);
        const std::string url = completionsUrl();

        std::string response_body;
        long http_status = 0;

        static std::once_flag global_init_flag;
        std::call_once(global_init_flag, [] { curl_global_init(CURL_GLOBAL_DEFAULT); });

        CURL* curl = curl_easy_init();
        if (curl == nullptr) {
            // Внутренний сбой инициализации транспорта — категория 5
            // (C4 §5.4): не маскируется под исход о неудаче.
            throw std::runtime_error("curl_easy_init failed");
        }

        // Стражи RAII (F-1): ресурсы освобождаются на каждом пути выхода,
        // включая исключения при подготовке запроса и его выполнении.
        // curl_easy_cleanup(nullptr) и curl_slist_free_all(NULL) — безопасные
        // no-op, поэтому стражи корректны и для нулевых указателей.
        std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> curl_guard(
            curl, &curl_easy_cleanup);

        std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> headers_guard(
            nullptr, &curl_slist_free_all);
        // Отказ выделения не конвертируется молча: неудачный append бросает
        // (категория 5, C4 §5.4) — запрос не уходит без заголовков.
        // curl_slist_append возвращает головной указатель списка; при
        // неудаче — nullptr (страж освободит существующий список при
        // раскрутке стека).
        curl_slist* head =
            curl_slist_append(nullptr, "Content-Type: application/json");
        if (head == nullptr) {
            throw std::bad_alloc();
        }
        headers_guard.reset(head);
        if (config.api_token.has_value()) {
            const std::string auth_header = "Authorization: Bearer " + *config.api_token;
            if (curl_slist_append(headers_guard.get(), auth_header.c_str()) == nullptr) {
                throw std::bad_alloc();
            }
        }

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.data());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers_guard.get());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);
        // Timeout сознательно НЕ установлен: C4 §6.7 — timeout/cancellation
        // интерфейсом не предоставляются и остаются unspecified; молчание
        // контракта не должно толковаться как наличие таймаута.

        const CURLcode rc = curl_easy_perform(curl);
        if (rc == CURLE_OK) {
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);
        }

        // CURLE_WRITE_ERROR: колбэк записи не сработал — единственная причина —
        // исключение при захвате ответа (отказ выделения). Это НЕ транспортный
        // сбой: провайдер уже ответил. Отображение в ProviderUnavailable
        // ложно утверждало бы «ответ не получен», поэтому fail-fast через
        // bad_alloc (C4 §5.4, §6.10: исключения вне таксономии гарантий не
        // покрывают; состояние не сохраняется — частичного состояния нет).
        if (rc == CURLE_WRITE_ERROR) {
            throw std::bad_alloc();
        }

        // C4 §5.2: сбой транспорта — ProviderUnavailable. Исход не
        // утверждает, что запрос был отправлен или обработан (fact limits,
        // C4 §1.2): ответ не получен — более ничего не устанавливается.
        if (rc != CURLE_OK) {
            return SubmitResult{SubmitResult::Kind::ProviderUnavailable,
                                std::nullopt, std::nullopt, std::nullopt};
        }

        // Провайдер ответил (код состояния HTTP получен).
        if (http_status >= 200 && http_status < 300) {
            const std::optional<std::string> content = extractResponseContent(response_body);
            if (content.has_value()) {
                // C4 §3.1: текст как получен, без трансформации; идентичность
                // провайдера записывается из конфигурации.
                return SubmitResult{SubmitResult::Kind::Succeeded,
                                    content, std::nullopt, config.provider_identity};
            }
            // 2xx, но форма ответа не извлекается. Провайдер ответил — это
            // не Succeeded (текст неизвестен) и не транспортный сбой.
            // Сообщается как ProviderError с детализацией = тело ответа как
            // есть: видимый исход без тихой конвертации категорий (C4 §5.2).
            return SubmitResult{SubmitResult::Kind::ProviderError,
                                std::nullopt, response_body, config.provider_identity};
        }

        // Невалидный код состояния HTTP: провайдер вернул отказ/ошибку.
        // Детализация — error.message провайдера, если форма извлекается;
        // иначе тело ответа как есть (провайдер вернул ответ — C4 §3.1).
        const std::optional<std::string> detail = extractErrorDetail(response_body);
        return SubmitResult{SubmitResult::Kind::ProviderError,
                            std::nullopt,
                            detail.value_or(response_body),
                            config.provider_identity};
    }
};

// ---------------------------------------------------------------------------

ModelProviderAdapter::ModelProviderAdapter(const ProviderConfig& config)
    : impl_(std::make_unique<Impl>(config))
{
    // C4 §3.2/§5.1: невалидная конфигурация отклоняется при конструировании
    // (категория 1 — std::invalid_argument). Сконструированный объект
    // обладает рабочей конфигурацией.
    if (config.endpoint.empty() || isBlank(config.endpoint)) {
        throw std::invalid_argument("provider endpoint must be non-empty");
    }
    const bool has_http_scheme =
        config.endpoint.rfind("http://", 0) == 0 || config.endpoint.rfind("https://", 0) == 0;
    if (!has_http_scheme) {
        throw std::invalid_argument("provider endpoint must use http:// or https:// scheme");
    }
    if (config.model.empty() || isBlank(config.model)) {
        throw std::invalid_argument("provider model must be non-empty");
    }
    if (config.provider_identity.empty() || isBlank(config.provider_identity)) {
        throw std::invalid_argument("provider identity must be non-empty");
    }
}

ModelProviderAdapter::~ModelProviderAdapter() = default;

SubmitResult ModelProviderAdapter::Submit(const ProviderRequest& request)
{
    return impl_->submit(request);
}

} // namespace adr::provider
