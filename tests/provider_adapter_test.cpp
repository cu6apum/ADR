// Контрактные тесты adr_provider_adapter (ADR-CONTRACT-004, Approved).
//
// Ожидания выводятся из контракта C4 (§3.1, §4, §5, §8), а не из
// реализации (ADR-STD-001 §5). Контролируемый провайдер — локальный
// сервер HTTP в тест-процессе с заданными ответами (C4 §6.9, §8):
// наблюдаемое поведение границы детерминировано и воспроизводимо.
// Счётчик запросов делает «ровно одна попытка на вызов» наблюдаемым
// (C4 §8 no-retry test; паттерн дельта-учёта repository_contract).
//
// Инварианты, вакуальные на уровне кода (паттерн T10 task_management_test):
//   - persistence-isolation (C4 §6.1): в адаптере нет файловых/БД-операций —
//     ни одна единица трансляции не включает facility персистентности;
//   - no-Task-awareness (C4 §2.3, §4.3): публичный интерфейс не содержит
//     типов Task/adr_core — зависимость отсутствует физически.

#include "model_provider_adapter.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

// ---------------------------------------------------------------------------
// Локальный хэндлер проверок — паттерн tests/repository_contract.hpp.
// ---------------------------------------------------------------------------

int g_checks = 0;
int g_failures = 0;

#define PA_CHECK(...)                                                          \
    do {                                                                       \
        ++g_checks;                                                            \
        if (!(__VA_ARGS__)) {                                                  \
            ++g_failures;                                                      \
            std::cerr << "FAIL: " << #__VA_ARGS__ << "  (" << __FILE__         \
                      << ":" << __LINE__ << ")\n";                             \
        }                                                                      \
    } while (0)

using adr::provider::ModelProviderAdapter;
using adr::provider::ProviderConfig;
using adr::provider::ProviderRequest;
using adr::provider::SubmitResult;

// ---------------------------------------------------------------------------
// Контролируемый провайдер: однопоточный сервер HTTP на 127.0.0.1 с
// заданным (scripted) ответом на каждый запрос. Считает запросы и
// запоминает тело последнего запроса.
// ---------------------------------------------------------------------------

class FakeProvider {
public:
    ~FakeProvider() { stop(); }

    void start(int status, const std::string& body)
    {
        status_ = status;
        response_ = buildResponse(status, body);

        listen_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
        if (listen_fd_ < 0) {
            throw std::runtime_error("socket() failed");
        }
        const int one = 1;
        ::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = 0; // эфемерный порт
        if (::bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
            throw std::runtime_error("bind() failed");
        }
        socklen_t len = sizeof(addr);
        ::getsockname(listen_fd_, reinterpret_cast<sockaddr*>(&addr), &len);
        port_ = ntohs(addr.sin_port);

        if (::listen(listen_fd_, 8) < 0) {
            throw std::runtime_error("listen() failed");
        }

        running_ = true;
        thread_ = std::thread([this] { run(); });
    }

    int port() const { return port_; }

    std::size_t requestCount() const { return requests_.load(); }

    std::string lastRequestBody()
    {
        std::lock_guard<std::mutex> lock(body_mutex_);
        return last_body_;
    }

    // Заголовки последнего запроса как получены (F-2): проверка формы
    // Authorization без раскрытия значения токена в выводе тестов.
    std::string lastRequestHeaders()
    {
        std::lock_guard<std::mutex> lock(body_mutex_);
        return last_headers_;
    }

    void stop()
    {
        if (!running_) {
            return;
        }
        running_ = false;
        if (thread_.joinable()) {
            thread_.join();
        }
        if (listen_fd_ >= 0) {
            (void)::close(listen_fd_);
            listen_fd_ = -1;
        }
    }

private:
    static std::string buildResponse(int status, const std::string& body)
    {
        std::string response = "HTTP/1.1 " + std::to_string(status) + " X\r\n"
                               "Content-Type: application/json\r\n"
                               "Content-Length: " + std::to_string(body.size()) + "\r\n"
                               "Connection: close\r\n\r\n";
        response += body;
        return response;
    }

    void run()
    {
        while (running_) {
            pollfd pfd{listen_fd_, POLLIN, 0};
            const int ready = ::poll(&pfd, 1, 50);
            if (ready <= 0) {
                continue; // таймаут — снова проверяем running_
            }
            const int conn = ::accept(listen_fd_, nullptr, nullptr);
            if (conn < 0) {
                continue;
            }
            handleConnection(conn);
            ::close(conn);
        }
    }

    void handleConnection(int conn)
    {
        // Чтение заголовков до "\r\n\r\n".
        std::string buffer;
        char chunk[4096];
        std::size_t content_length = 0;
        bool headers_done = false;
        std::string request_headers;
        while (!headers_done) {
            const ssize_t n = ::recv(conn, chunk, sizeof(chunk), 0);
            if (n <= 0) {
                return;
            }
            buffer.append(chunk, static_cast<std::size_t>(n));
            const std::size_t sep = buffer.find("\r\n\r\n");
            if (sep != std::string::npos) {
                headers_done = true;
                // Парсинг Content-Length из заголовков.
                const std::string headers = buffer.substr(0, sep);
                request_headers = headers;
                const std::string key = "Content-Length: ";
                std::size_t pos = headers.find(key);
                if (pos != std::string::npos) {
                    content_length = std::stoul(headers.substr(pos + key.size()));
                }
                buffer.erase(0, sep + 4);
            }
        }
        // Дочтение тела запроса до Content-Length.
        while (buffer.size() < content_length) {
            const ssize_t n = ::recv(conn, chunk, sizeof(chunk), 0);
            if (n <= 0) {
                break;
            }
            buffer.append(chunk, static_cast<std::size_t>(n));
        }

        {
            std::lock_guard<std::mutex> lock(body_mutex_);
            last_body_ = buffer;
            last_headers_ = request_headers;
        }
        ++requests_;

        // Отправка заданного ответа.
        std::size_t sent = 0;
        while (sent < response_.size()) {
            const ssize_t n = ::send(conn, response_.data() + sent, response_.size() - sent, 0);
            if (n <= 0) {
                break;
            }
            sent += static_cast<std::size_t>(n);
        }
    }

    int listen_fd_ = -1;
    int port_ = 0;
    int status_ = 200;
    std::string response_;
    std::atomic<bool> running_{false};
    std::atomic<std::size_t> requests_{0};
    std::mutex body_mutex_;
    std::string last_body_;
    std::string last_headers_;
    std::thread thread_;
};

// Порт, на котором никто не слушает (для ProviderUnavailable): bind(0),
// чтение порта, close — порт остаётся свободным и закрытым.
int closedPort()
{
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    ::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    socklen_t len = sizeof(addr);
    ::getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &len);
    const int port = ntohs(addr.sin_port);
    (void)::close(fd);
    return port;
}

ProviderConfig configFor(int port)
{
    ProviderConfig config;
    config.endpoint = "http://127.0.0.1:" + std::to_string(port) + "/v1";
    config.model = "test-model";
    config.provider_identity = "strata-test";
    return config;
}

// Стандартный успешный ответ в форме OpenAI.
constexpr const char* kOkBody =
    R"({"id":"chatcmpl-1","object":"chat.completion","created":0,"model":"test-model","choices":[{"index":0,"message":{"role":"assistant","content":"Hello, ADR"},"finish_reason":"stop"}],"usage":{"prompt_tokens":1,"completion_tokens":2}})";

constexpr const char* kErrorBody =
    R"({"error":{"type":"invalid_request_error","message":"model not found"}})";

// ---------------------------------------------------------------------------
// T1 — Outcome tests (C4 §8): три исхода различимы; неудача никогда не
// наблюдается как Succeeded.
// ---------------------------------------------------------------------------

static void testSucceeded()
{
    FakeProvider provider;
    provider.start(200, kOkBody);
    ModelProviderAdapter adapter(configFor(provider.port()));

    ProviderRequest request;
    request.work_statement = "do the thing";
    const SubmitResult result = adapter.Submit(request);

    PA_CHECK(result.kind == SubmitResult::Kind::Succeeded);
    PA_CHECK(result.response_text.has_value());
    PA_CHECK(result.response_text.value() == "Hello, ADR");
    // Идентичность провайдера записывается из конфигурации (C4 §3.1).
    PA_CHECK(result.provider_identity.has_value());
    PA_CHECK(result.provider_identity.value() == "strata-test");
    // Успех не несёт детализацию ошибки.
    PA_CHECK(!result.error_detail.has_value());
    // Ровно одна попытка вызова (C4 §8 no-retry test).
    PA_CHECK(provider.requestCount() == 1);
}

static void testProviderError()
{
    FakeProvider provider;
    provider.start(400, kErrorBody);
    ModelProviderAdapter adapter(configFor(provider.port()));

    ProviderRequest request;
    request.work_statement = "do the thing";
    const SubmitResult result = adapter.Submit(request);

    PA_CHECK(result.kind == SubmitResult::Kind::ProviderError);
    // Детализация — текст, предоставленный провайдером (C4 §3.1).
    PA_CHECK(result.error_detail.has_value());
    PA_CHECK(result.error_detail.value() == "model not found");
    // Провайдер ответил — идентичность записывается (C4 §3.1).
    PA_CHECK(result.provider_identity.has_value());
    PA_CHECK(result.provider_identity.value() == "strata-test");
    // Ошибка не несёт текст ответа.
    PA_CHECK(!result.response_text.has_value());
    PA_CHECK(provider.requestCount() == 1);
}

static void testProviderUnavailable()
{
    const int port = closedPort();
    ModelProviderAdapter adapter(configFor(port));

    ProviderRequest request;
    request.work_statement = "do the thing";
    const SubmitResult result = adapter.Submit(request);

    // C4 §5.2 / §8 fact-limits test: исход не утверждает ни отправку, ни
    // обработку; текст ответа отсутствует; признак успеха отсутствует.
    PA_CHECK(result.kind == SubmitResult::Kind::ProviderUnavailable);
    PA_CHECK(!result.response_text.has_value());
    PA_CHECK(!result.error_detail.has_value());
    PA_CHECK(result.kind != SubmitResult::Kind::Succeeded);
}

// ---------------------------------------------------------------------------
// T2 — Invalid-input tests (C4 §8): пустой/whitespace work statement
// отклоняется std::invalid_argument ДО любой попытки транспорта
// (наблюдаемо как ноль внешних запросов).
// ---------------------------------------------------------------------------

static void testInvalidInput()
{
    FakeProvider provider;
    provider.start(200, kOkBody);
    ModelProviderAdapter adapter(configFor(provider.port()));

    bool threw_empty = false;
    try {
        ProviderRequest request; // work_statement пуст по умолчанию
        (void)adapter.Submit(request);
    } catch (const std::invalid_argument&) {
        threw_empty = true;
    }
    PA_CHECK(threw_empty);

    bool threw_blank = false;
    try {
        ProviderRequest request;
        request.work_statement = "   \t\n ";
        (void)adapter.Submit(request);
    } catch (const std::invalid_argument&) {
        threw_blank = true;
    }
    PA_CHECK(threw_blank);

    // Ноль внешних запросов: отклонение до транспорта (C4 §5.1).
    PA_CHECK(provider.requestCount() == 0);
}

// ---------------------------------------------------------------------------
// T3 — No-retry test (C4 §8): один вызов = ровно одна попытка, в том числе
// после исхода о неудаче.
// ---------------------------------------------------------------------------

static void testNoRetryAfterFailure()
{
    FakeProvider provider;
    provider.start(500, kErrorBody);
    ModelProviderAdapter adapter(configFor(provider.port()));

    ProviderRequest request;
    request.work_statement = "do the thing";
    const SubmitResult result = adapter.Submit(request);
    PA_CHECK(result.kind == SubmitResult::Kind::ProviderError);
    // После исхода о неудаче — по-прежнему ровно одна попытка (C4 §4.3).
    PA_CHECK(provider.requestCount() == 1);

    // Повторная отправка — новая попытка со своим исходом (C4 §6.4).
    const SubmitResult again = adapter.Submit(request);
    PA_CHECK(again.kind == SubmitResult::Kind::ProviderError);
    PA_CHECK(provider.requestCount() == 2);
}

// ---------------------------------------------------------------------------
// T4 — No-transformation test (C4 §8): возвращённый текст равен ответу
// контролируемого провайдера байт-в-байт (включая экранирования JSON и
// юникод-декодирование — transport necessity захвата текста).
// ---------------------------------------------------------------------------

static void testNoTransformation()
{
    // Тело ответа с экранированными символами и \u-последовательностями:
    // \n, \" , \\ , \u0041 ('A'), \u0416 (Ж, UTF-8: D0 96).
    const std::string body =
        R"({"choices":[{"message":{"role":"assistant","content":"line1\nline2 \"quoted\" \\ back \u0041\u0416"}}]})";
    FakeProvider provider;
    provider.start(200, body);
    ModelProviderAdapter adapter(configFor(provider.port()));

    ProviderRequest request;
    request.work_statement = "do the thing";
    const SubmitResult result = adapter.Submit(request);

    PA_CHECK(result.kind == SubmitResult::Kind::Succeeded);
    PA_CHECK(result.response_text.has_value());
    const std::string expected = "line1\nline2 \"quoted\" \\ back A\xd0\x96";
    PA_CHECK(result.response_text.value() == expected);
}

// Пустой content провайдера — ответ получен; ADR не оценивает качество
// (C4 §2.3): исход Succeeded с пустым текстом, без тихой подмены исхода.
static void testEmptyContentIsSucceeded()
{
    const std::string body =
        R"({"choices":[{"message":{"role":"assistant","content":"","reasoning_content":"..."}}]})";
    FakeProvider provider;
    provider.start(200, body);
    ModelProviderAdapter adapter(configFor(provider.port()));

    ProviderRequest request;
    request.work_statement = "do the thing";
    const SubmitResult result = adapter.Submit(request);

    PA_CHECK(result.kind == SubmitResult::Kind::Succeeded);
    PA_CHECK(result.response_text.has_value());
    PA_CHECK(result.response_text.value().empty());
}

// ---------------------------------------------------------------------------
// T5 — Configuration validation (C4 §3.2, §5.1): невалидная конфигурация
// отклоняется при конструировании (категория 1).
// ---------------------------------------------------------------------------

static void testInvalidConfiguration()
{
    const auto expectThrow = [](const ProviderConfig& config) {
        try {
            ModelProviderAdapter adapter(config);
            return false;
        } catch (const std::invalid_argument&) {
            return true;
        }
    };

    ProviderConfig base = configFor(1);
    PA_CHECK(!expectThrow(base)); // валидная конфигурация конструируется

    ProviderConfig empty_endpoint = base;
    empty_endpoint.endpoint.clear();
    PA_CHECK(expectThrow(empty_endpoint));

    ProviderConfig bad_scheme = base;
    bad_scheme.endpoint = "ftp://127.0.0.1:1/v1";
    PA_CHECK(expectThrow(bad_scheme));

    ProviderConfig empty_model = base;
    empty_model.model.clear();
    PA_CHECK(expectThrow(empty_model));

    ProviderConfig blank_identity = base;
    blank_identity.provider_identity = "   ";
    PA_CHECK(expectThrow(blank_identity));
}

// ---------------------------------------------------------------------------
// T6 — Документированные отображения формы ответа (внутренняя логика
// транспорта; контракт требует видимого исхода без тихой конвертации, C4 §5.2).
// ---------------------------------------------------------------------------

// 2xx, но форма ответа не извлекается: провайдер ответил — это не Succeeded
// (текст неизвестен) и не транспортный сбой; детализация = тело как есть.
static void testUnparseableSuccessBody()
{
    FakeProvider provider;
    provider.start(200, "not json at all");
    ModelProviderAdapter adapter(configFor(provider.port()));

    ProviderRequest request;
    request.work_statement = "do the thing";
    const SubmitResult result = adapter.Submit(request);

    PA_CHECK(result.kind == SubmitResult::Kind::ProviderError);
    PA_CHECK(result.error_detail.has_value());
    PA_CHECK(result.error_detail.value() == "not json at all");
    PA_CHECK(result.provider_identity.has_value());
}

// Ответ об ошибке без извлекаемого message: детализация = тело как есть.
static void testErrorBodyWithoutMessage()
{
    const std::string body = R"({"error":{"type":"overloaded"}})";
    FakeProvider provider;
    provider.start(503, body);
    ModelProviderAdapter adapter(configFor(provider.port()));

    ProviderRequest request;
    request.work_statement = "do the thing";
    const SubmitResult result = adapter.Submit(request);

    PA_CHECK(result.kind == SubmitResult::Kind::ProviderError);
    PA_CHECK(result.error_detail.has_value());
    PA_CHECK(result.error_detail.value() == body);
}

// ---------------------------------------------------------------------------
// T7 — Caller context транспортируется как есть (C4 §3.1: не валидируется).
// ---------------------------------------------------------------------------

static void testCallerContextTransported()
{
    FakeProvider provider;
    provider.start(200, kOkBody);
    ModelProviderAdapter adapter(configFor(provider.port()));

    ProviderRequest request;
    request.work_statement = "do the thing";
    request.caller_context = "extra context";
    const SubmitResult result = adapter.Submit(request);

    PA_CHECK(result.kind == SubmitResult::Kind::Succeeded);
    const std::string sent = provider.lastRequestBody();
    PA_CHECK(sent.find("do the thing") != std::string::npos);
    PA_CHECK(sent.find("extra context") != std::string::npos);
}

// ---------------------------------------------------------------------------
// F-2 — заголовок авторизации: при настроенном токене точная форма
// "Authorization: Bearer ..."; токен отсутствует в теле запроса; без
// токена заголовок не отправляется. Значение токена в вывод тестов не
// попадает (проверяется форма, а не сам секрет; токен ниже — синтетический).
// ---------------------------------------------------------------------------

static void testAuthorizationHeader()
{
    const std::string token = "test-token-123"; // синтетическое значение, не секрет

    // С токеном: точный заголовок; токен только в заголовке, не в теле.
    {
        FakeProvider provider;
        provider.start(200, kOkBody);
        ProviderConfig config = configFor(provider.port());
        config.api_token = token;
        ModelProviderAdapter adapter(config);

        ProviderRequest request;
        request.work_statement = "do the thing";
        const SubmitResult result = adapter.Submit(request);
        PA_CHECK(result.kind == SubmitResult::Kind::Succeeded);

        const std::string headers = provider.lastRequestHeaders();
        PA_CHECK(headers.find("Authorization: Bearer " + token) != std::string::npos);
        PA_CHECK(provider.lastRequestBody().find(token) == std::string::npos);
    }

    // Без токена: заголовок авторизации не отправляется.
    {
        FakeProvider provider;
        provider.start(200, kOkBody);
        ModelProviderAdapter adapter(configFor(provider.port()));

        ProviderRequest request;
        request.work_statement = "do the thing";
        const SubmitResult result = adapter.Submit(request);
        PA_CHECK(result.kind == SubmitResult::Kind::Succeeded);
        PA_CHECK(provider.lastRequestHeaders().find("Authorization") == std::string::npos);
    }
}

} // namespace

int main()
{
    testSucceeded();
    testProviderError();
    testProviderUnavailable();
    testInvalidInput();
    testNoRetryAfterFailure();
    testNoTransformation();
    testEmptyContentIsSucceeded();
    testInvalidConfiguration();
    testUnparseableSuccessBody();
    testErrorBodyWithoutMessage();
    testCallerContextTransported();
    testAuthorizationHeader();

    std::cout << "provider adapter contract tests: " << (g_checks - g_failures) << "/"
              << g_checks << " checks passed\n";
    if (g_failures != 0) {
        std::cerr << g_failures << " FAILURES\n";
        return 1;
    }
    return 0;
}
