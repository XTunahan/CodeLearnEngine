#include "infrastructure/ProviderClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QUrl>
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

    QUrl normalizeOllamaBaseUrl(const QString &urlText) {
        QUrl baseUrl = QUrl::fromUserInput(urlText);
        if (baseUrl.scheme().isEmpty())
            baseUrl.setScheme(QStringLiteral("http"));
        if (baseUrl.port() == -1)
            baseUrl.setPort(11434);
        return baseUrl;
    }
}

namespace infrastructure {
    ProviderClient::ProviderClient(QNetworkAccessManager *networkAccess)
        : m_network(networkAccess) {
    }

    RequestSpec ProviderClient::buildChatRequest(const domain::ProviderSettings &settings,
                                                 const QString &systemPrompt,
                                                 const QString &userPrompt,
                                                 const bool includeSystemPrompt) const {
        RequestSpec spec;
        const QString mergedUserText = includeSystemPrompt
                                           ? userPrompt
                                           : systemPrompt + QLatin1String("\n\n") + userPrompt;

        if (settings.provider == domain::Provider::OpenAi) {
            spec.url = QUrl(QStringLiteral("https://api.openai.com/v1/chat/completions"));
            spec.headers.append({QByteArray("Authorization"), QByteArray("Bearer ") + settings.apiKeyOrUrl.toUtf8()});

            QJsonArray messages;
            if (includeSystemPrompt)
                messages.append(QJsonObject{
                    {QStringLiteral("role"), QStringLiteral("system")}, {QStringLiteral("content"), systemPrompt}
                });
            messages.append(QJsonObject{
                {QStringLiteral("role"), QStringLiteral("user")}, {QStringLiteral("content"), mergedUserText}
            });

            spec.body.insert(QStringLiteral("model"), settings.model);
            spec.body.insert(QStringLiteral("messages"), messages);
            spec.ok = true;
            return spec;
        }

        if (settings.provider == domain::Provider::OpenRouter) {
            spec.url = QUrl(QStringLiteral("https://openrouter.ai/api/v1/chat/completions"));
            spec.headers.append({QByteArray("Authorization"), QByteArray("Bearer ") + settings.apiKeyOrUrl.toUtf8()});
            spec.headers.append({QByteArray("HTTP-Referer"), QByteArray("https://codelearnengine.local")});
            spec.headers.append({QByteArray("X-Title"), QByteArray("CodeLearnEngine")});

            QJsonArray messages;
            if (includeSystemPrompt)
                messages.append(QJsonObject{
                    {QStringLiteral("role"), QStringLiteral("system")}, {QStringLiteral("content"), systemPrompt}
                });
            messages.append(QJsonObject{
                {QStringLiteral("role"), QStringLiteral("user")}, {QStringLiteral("content"), mergedUserText}
            });

            spec.body.insert(QStringLiteral("model"), settings.model);
            spec.body.insert(QStringLiteral("messages"), messages);
            spec.ok = true;
            return spec;
        }

        if (settings.provider == domain::Provider::Gemini) {
            QString model = settings.model;
            if (model.startsWith(QStringLiteral("models/")))
                model = model.mid(QStringLiteral("models/").size());

            spec.url = QUrl(
                QStringLiteral(
                    "https://generativelanguage.googleapis.com/v1beta/models/%1:generateContent").arg(model));
            spec.headers.append({QByteArray("x-goog-api-key"), settings.apiKeyOrUrl.toUtf8()});

            if (includeSystemPrompt) {
                QJsonObject systemInstruction;
                systemInstruction.insert(QStringLiteral("parts"), QJsonArray{
                                             QJsonObject{{QStringLiteral("text"), systemPrompt}}
                                         });
                spec.body.insert(QStringLiteral("systemInstruction"), systemInstruction);
            }

            QJsonObject userPart;
            userPart.insert(QStringLiteral("role"), QStringLiteral("user"));
            userPart.insert(QStringLiteral("parts"), QJsonArray{QJsonObject{{QStringLiteral("text"), mergedUserText}}});
            spec.body.insert(QStringLiteral("contents"), QJsonArray{userPart});
            spec.ok = true;
            return spec;
        }

        if (settings.provider == domain::Provider::Ollama) {
            QUrl baseUrl = normalizeOllamaBaseUrl(settings.apiKeyOrUrl);
            if (!baseUrl.isValid()) {
                spec.errorMessage = localized(
                    settings.uiLanguage,
                    QStringLiteral("Ollama-URL ist ungültig."),
                    QStringLiteral("Ollama URL is invalid."));
                return spec;
            }

            spec.url = baseUrl;
            spec.url.setPath(QStringLiteral("/api/chat"));

            QJsonArray messages;
            if (includeSystemPrompt)
                messages.append(QJsonObject{
                    {QStringLiteral("role"), QStringLiteral("system")}, {QStringLiteral("content"), systemPrompt}
                });
            messages.append(QJsonObject{
                {QStringLiteral("role"), QStringLiteral("user")}, {QStringLiteral("content"), mergedUserText}
            });

            spec.body.insert(QStringLiteral("model"), settings.model);
            spec.body.insert(QStringLiteral("messages"), messages);
            spec.body.insert(QStringLiteral("stream"), false);
            spec.ok = true;
            return spec;
        }

        spec.errorMessage = localized(
            settings.uiLanguage,
            QStringLiteral("Unbekannter Anbieter."),
            QStringLiteral("Unknown provider."));
        return spec;
    }

    QNetworkReply *ProviderClient::postJson(const RequestSpec &spec) const {
        if (!m_network || !spec.ok)
            return nullptr;

        QNetworkRequest request(spec.url);
#if defined(APP_ENABLE_NETWORK_TIMEOUTS)
        request.setTransferTimeout(kNetworkTimeoutMs);
#endif
        request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
        for (const auto &header: spec.headers)
            request.setRawHeader(header.first, header.second);

        return m_network->post(request, QJsonDocument(spec.body).toJson(QJsonDocument::Compact));
    }
}
