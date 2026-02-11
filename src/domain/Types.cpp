#include "domain/Types.h"

namespace domain {
    Provider providerFromString(const QString &value) {
        const QString normalized = value.trimmed().toLower();
        if (normalized == QLatin1String("gemini"))
            return Provider::Gemini;
        if (normalized == QLatin1String("openai"))
            return Provider::OpenAi;
        if (normalized == QLatin1String("openrouter"))
            return Provider::OpenRouter;
        if (normalized == QLatin1String("ollama"))
            return Provider::Ollama;
        return Provider::Unknown;
    }

    QString providerToString(const Provider provider) {
        switch (provider) {
            case Provider::Gemini:
                return QStringLiteral("gemini");
            case Provider::OpenAi:
                return QStringLiteral("openai");
            case Provider::OpenRouter:
                return QStringLiteral("openrouter");
            case Provider::Ollama:
                return QStringLiteral("ollama");
            case Provider::Unknown:
            default:
                return QString();
        }
    }
}
