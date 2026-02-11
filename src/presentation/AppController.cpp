#include "presentation/AppController.h"
#include "presentation/SettingsController.h"
#include "domain/PromptBuilder.h"
#include "domain/Types.h"
#include "infrastructure/ProviderParsers.h"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QtGlobal>

namespace {
    bool isGermanUi(const QString &uiLanguage) {
        return uiLanguage.trimmed().compare(QLatin1String("de"), Qt::CaseInsensitive) == 0;
    }

    QString localized(const QString &uiLanguage, const QString &de, const QString &en) {
        return isGermanUi(uiLanguage) ? de : en;
    }
}

namespace presentation {
    AppController::AppController(SettingsController *settingsController, QObject *parent)
        : QObject(parent),
          m_settingsController(settingsController),
          m_network(new QNetworkAccessManager(this)),
          m_providerClient(m_network) {
    }

    QString AppController::generatedTaskText() const {
        return m_generatedTaskText;
    }

    int AppController::inputTokens() const {
        return m_inputTokens;
    }

    int AppController::outputTokens() const {
        return m_outputTokens;
    }

    bool AppController::isRequestRunning() const {
        return m_isRequestRunning;
    }

    void AppController::generateTask(const QString &language,
                                     const QString &level,
                                     const QString &topic) {
        setGeneratedTaskText(QString());
        setInputTokens(0);
        setOutputTokens(0);

        ++m_requestId;
        cancelRequest();

        if (!m_settingsController) {
            setGeneratedTaskText(QStringLiteral("Settings unavailable."));
            return;
        }

        const QString uiLanguage = m_settingsController->uiLanguage().trimmed().isEmpty()
                                       ? QStringLiteral("en")
                                       : m_settingsController->uiLanguage().trimmed();

        const domain::Provider provider = domain::providerFromString(m_settingsController->provider());
        const QString model = m_settingsController->selectedModel().trimmed();
        const QString apiKeyOrUrl = m_settingsController->apiKeyOrUrl().trimmed();

        if (provider == domain::Provider::Unknown) {
            setGeneratedTaskText(localized(
                uiLanguage,
                QStringLiteral("Bitte einen Anbieter auswählen."),
                QStringLiteral("Please select a provider.")));
            return;
        }
        if (model.isEmpty()) {
            setGeneratedTaskText(localized(
                uiLanguage,
                QStringLiteral("Bitte ein Modell auswählen."),
                QStringLiteral("Please select a model.")));
            return;
        }
        if (provider == domain::Provider::Ollama && apiKeyOrUrl.isEmpty()) {
            setGeneratedTaskText(localized(
                uiLanguage,
                QStringLiteral("Bitte die Ollama-IP/URL angeben."),
                QStringLiteral("Please enter the Ollama IP/URL.")));
            return;
        }
        if (provider != domain::Provider::Ollama && apiKeyOrUrl.isEmpty()) {
            setGeneratedTaskText(localized(
                uiLanguage,
                QStringLiteral("Bitte einen API Key angeben."),
                QStringLiteral("Please enter an API key.")));
            return;
        }

        const domain::GenerationRequest request{language, level, topic, uiLanguage};
        const QString systemPrompt = domain::PromptBuilder::buildGenerationSystemPrompt(uiLanguage);
        const QString userPrompt = domain::PromptBuilder::buildGenerationUserPrompt(request);

        const domain::ProviderSettings settings{provider, apiKeyOrUrl, model, uiLanguage};

        const infrastructure::RequestSpec spec = m_providerClient.buildChatRequest(
            settings, systemPrompt, userPrompt, true);
        if (!spec.ok) {
            setGeneratedTaskText(spec.errorMessage.isEmpty()
                                     ? localized(
                                         uiLanguage,
                                         QStringLiteral("Anfrage konnte nicht vorbereitet werden."),
                                         QStringLiteral("Request could not be prepared."))
                                     : spec.errorMessage);
            setRequestRunning(false);
            return;
        }

        QNetworkReply *reply = m_providerClient.postJson(spec);
        if (!reply) {
            setGeneratedTaskText(localized(
                uiLanguage,
                QStringLiteral("Anfrage konnte nicht gestartet werden."),
                QStringLiteral("Request could not be started.")));
            setRequestRunning(false);
            return;
        }

        m_activeReply = reply;
        setRequestRunning(true);
        const quint64 requestId = m_requestId;

        connect(reply, &QNetworkReply::finished, this, [this, reply, settings, requestId, uiLanguage]() {
            if (requestId != m_requestId) {
                reply->deleteLater();
                return;
            }

            const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QNetworkReply::NetworkError networkError = reply->error();
            const QString errorText = reply->errorString();

            if (networkError == QNetworkReply::OperationCanceledError) {
                reply->deleteLater();
                if (reply == m_activeReply)
                    m_activeReply = nullptr;
                setRequestRunning(false);
                return;
            }

            const QByteArray raw = reply->isOpen() ? reply->readAll() : QByteArray();
            reply->deleteLater();
            if (reply == m_activeReply)
                m_activeReply = nullptr;

            const bool failed = networkError != QNetworkReply::NoError || statusCode >= 400;
            if (failed) {
                QString details = localized(
                        uiLanguage,
                        QStringLiteral("API-Anfrage fehlgeschlagen (%1)."),
                        QStringLiteral("API request failed (%1)."))
                                      .arg(domain::providerToString(settings.provider));
                if (statusCode > 0)
                    details += QStringLiteral(" HTTP %1.").arg(statusCode);
                if (!errorText.isEmpty())
                    details += QStringLiteral(" %1").arg(errorText);
                const QString body = infrastructure::ProviderParsers::clipResponseBody(raw);
                if (!body.isEmpty())
                    details += localized(
                        uiLanguage,
                        QStringLiteral("\n\nAntwort:\n%1"),
                        QStringLiteral("\n\nResponse:\n%1")).arg(body);
                setGeneratedTaskText(details);
                setRequestRunning(false);
                return;
            }

            const auto parsed = infrastructure::ProviderParsers::parseContentResponse(settings.provider, raw);
            if (!parsed.ok) {
                QString details = localized(
                        uiLanguage,
                        QStringLiteral("Antwort konnte nicht gelesen werden (%1)."),
                        QStringLiteral("Response could not be parsed (%1)."))
                                      .arg(domain::providerToString(settings.provider));
                const QString body = infrastructure::ProviderParsers::clipResponseBody(raw);
                if (!body.isEmpty())
                    details += localized(
                        uiLanguage,
                        QStringLiteral("\n\nAntwort:\n%1"),
                        QStringLiteral("\n\nResponse:\n%1")).arg(body);
                setGeneratedTaskText(details);
                setRequestRunning(false);
                return;
            }

            setGeneratedTaskText(parsed.text.trimmed());
            setInputTokens(parsed.inputTokens);
            setOutputTokens(parsed.outputTokens);
            if (parsed.inputTokens > 0 || parsed.outputTokens > 0)
                emit usageReported(parsed.inputTokens, parsed.outputTokens);
            setRequestRunning(false);
        });
    }

    void AppController::cancelRequest() {
        if (!m_activeReply)
            return;
        m_activeReply->abort();
        setRequestRunning(false);
    }

    void AppController::setGeneratedTaskText(const QString &text) {
        if (m_generatedTaskText == text)
            return;
        m_generatedTaskText = text;
        emit generatedTaskTextChanged();
    }

    void AppController::setInputTokens(const int value) {
        if (m_inputTokens == value)
            return;
        m_inputTokens = value;
        emit inputTokensChanged();
    }

    void AppController::setOutputTokens(const int value) {
        if (m_outputTokens == value)
            return;
        m_outputTokens = value;
        emit outputTokensChanged();
    }

    void AppController::setRequestRunning(const bool value) {
        if (m_isRequestRunning == value)
            return;
        m_isRequestRunning = value;
        emit isRequestRunningChanged();
    }
}
