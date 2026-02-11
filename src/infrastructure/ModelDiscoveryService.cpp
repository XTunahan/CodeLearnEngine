#include "infrastructure/ModelDiscoveryService.h"
#include "infrastructure/ProviderParsers.h"

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QUrl>
#include <QUrlQuery>
#include <QtGlobal>

namespace {
#if defined(APP_ENABLE_NETWORK_TIMEOUTS)
    constexpr int kNetworkTimeoutMs = 30000;
#endif

    bool isGermanUi(const QString &uiLanguage) {
        return uiLanguage.trimmed().compare(QLatin1String("de"), Qt::CaseInsensitive) == 0;
    }

    QString localized(const QString &uiLanguage, const QString &de, const QString &en) {
        return isGermanUi(uiLanguage) ? de : en;
    }

    QUrl normalizeOllamaUrl(const QString &urlText) {
        QUrl url = QUrl::fromUserInput(urlText);
        if (url.scheme().isEmpty())
            url.setScheme(QStringLiteral("http"));
        if (url.port() == -1)
            url.setPort(11434);
        return url;
    }
}

namespace infrastructure {
    ModelDiscoveryService::ModelDiscoveryService(QNetworkAccessManager *networkAccess)
        : m_network(networkAccess) {
    }

    QNetworkReply *ModelDiscoveryService::fetchModels(const domain::Provider provider,
                                                      const QString &apiKeyOrUrl,
                                                      const QString &uiLanguage,
                                                      QString *errorMessage) const {
        if (!m_network) {
            if (errorMessage)
                *errorMessage = localized(
                    uiLanguage,
                    QStringLiteral("Netzwerk ist nicht verfügbar."),
                    QStringLiteral("Network is unavailable."));
            return nullptr;
        }

        QNetworkRequest request;

        if (provider == domain::Provider::Ollama) {
            QUrl url = normalizeOllamaUrl(apiKeyOrUrl);
            if (!url.isValid()) {
                if (errorMessage)
                    *errorMessage = localized(
                        uiLanguage,
                        QStringLiteral("Ollama-URL ist ungültig."),
                        QStringLiteral("Ollama URL is invalid."));
                return nullptr;
            }
            url.setPath(QStringLiteral("/api/tags"));
            request.setUrl(url);
        } else if (provider == domain::Provider::OpenAi) {
            request.setUrl(QUrl(QStringLiteral("https://api.openai.com/v1/models")));
            request.setRawHeader(QByteArray("Authorization"), QByteArray("Bearer ") + apiKeyOrUrl.toUtf8());
        } else if (provider == domain::Provider::OpenRouter) {
            request.setUrl(QUrl(QStringLiteral("https://openrouter.ai/api/v1/models")));
            request.setRawHeader(QByteArray("Authorization"), QByteArray("Bearer ") + apiKeyOrUrl.toUtf8());
            request.setRawHeader(QByteArray("HTTP-Referer"), QByteArray("https://codelearnengine.local"));
            request.setRawHeader(QByteArray("X-Title"), QByteArray("CodeLearnEngine"));
        } else if (provider == domain::Provider::Gemini) {
            QUrl url(QStringLiteral("https://generativelanguage.googleapis.com/v1beta/models"));
            QUrlQuery query;
            query.addQueryItem(QStringLiteral("key"), apiKeyOrUrl);
            url.setQuery(query);
            request.setUrl(url);
        } else {
            if (errorMessage)
                *errorMessage = localized(
                    uiLanguage,
                    QStringLiteral("Unbekannter Anbieter."),
                    QStringLiteral("Unknown provider."));
            return nullptr;
        }

#if defined(APP_ENABLE_NETWORK_TIMEOUTS)
        request.setTransferTimeout(kNetworkTimeoutMs);
#endif

        return m_network->get(request);
    }

    QStringList ModelDiscoveryService::parseModels(const domain::Provider provider, const QByteArray &raw) const {
        return ProviderParsers::parseModelList(provider, raw);
    }
}
