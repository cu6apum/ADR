// Живая интеграционная проверка adr_provider_adapter против локального
// STRATA (ADR-CONTRACT-004): реальный запрос из ADR в STRATA и ответ
// модели через адаптер — первый содержательный рубеж задачи.
//
// Включается переменной окружения ADR_PROVIDER_LIVE_URL (базовый URL
// API, совместимого с OpenAI). Если переменная не задана — тест пропускается
// (exit 0), чтобы обычный прогон ctest не зависел от внешнего сервиса.
// Модель: ADR_PROVIDER_LIVE_MODEL (по умолчанию qwen4-35b-a3b).
//
// Учётные данные не используются и не копируются: локальный STRATA в
// текущей конфигурации принимает запросы без аутентификации (проверено
// пробой 2026-12-13). Секреты в этот файл не вносятся.

#include "model_provider_adapter.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

int main()
{
    const char* url = std::getenv("ADR_PROVIDER_LIVE_URL");
    if (url == nullptr || *url == '\0') {
        std::cout << "SKIP: ADR_PROVIDER_LIVE_URL not set — live STRATA check unavailable\n";
        return 0;
    }

    const char* model_env = std::getenv("ADR_PROVIDER_LIVE_MODEL");
    const std::string model =
        (model_env != nullptr && *model_env != '\0') ? model_env : "qwen4-35b-a3b";

    adr::provider::ProviderConfig config;
    config.endpoint = url;
    config.model = model;
    config.provider_identity = "strata-live";

    adr::provider::ModelProviderAdapter adapter(config);

    adr::provider::ProviderRequest request;
    request.work_statement = "Reply with exactly: OK";

    const adr::provider::SubmitResult result = adapter.Submit(request);

    if (result.kind != adr::provider::SubmitResult::Kind::Succeeded) {
        std::cerr << "FAIL: expected Succeeded, got kind="
                  << static_cast<int>(result.kind);
        if (result.error_detail.has_value()) {
            std::cerr << ", detail=" << *result.error_detail;
        }
        std::cerr << "\n";
        return 1;
    }
    if (!result.response_text.has_value() || result.response_text->empty()) {
        std::cerr << "FAIL: Succeeded without usable response text\n";
        return 1;
    }

    std::cout << "PASS: live STRATA response (" << result.response_text->size()
              << " chars, identity=" << (result.provider_identity.value_or("?")) << "): ";
    std::cout << result.response_text->substr(0, 200) << "\n";
    return 0;
}
