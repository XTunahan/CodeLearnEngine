#pragma once

#include <QString>

namespace domain {
    enum class Provider {
        Gemini,
        OpenAi,
        OpenRouter,
        Ollama,
        Unknown
    };

    struct GenerationRequest {
        QString language;
        QString difficulty;
        QString topic;
        QString uiLanguage;
    };

    struct ReviewRequest {
        QString taskText;
        QString solutionText;
        QString language;
        QString difficulty;
        QString uiLanguage;
    };

    struct ProviderSettings {
        Provider provider = Provider::Unknown;
        QString apiKeyOrUrl;
        QString model;
        QString uiLanguage;
    };

    struct UsageStats {
        int inputTokens = 0;
        int outputTokens = 0;
    };

    struct ReviewResult {
        QString feedback;
        int score = 0;
    };

    Provider providerFromString(const QString &value);

    QString providerToString(Provider provider);
}
