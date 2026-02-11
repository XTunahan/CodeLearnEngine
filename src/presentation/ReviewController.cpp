#include "presentation/ReviewController.h"
#include "presentation/SettingsController.h"
#include "domain/PromptBuilder.h"
#include "domain/ReviewScoringPolicy.h"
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
    ReviewController::ReviewController(SettingsController *settingsController, QObject *parent)
        : QObject(parent),
          m_settingsController(settingsController),
          m_network(new QNetworkAccessManager(this)),
          m_providerClient(m_network) {
    }

    QString ReviewController::feedbackText() const {
        return m_feedbackText;
    }

    int ReviewController::score() const {
        return m_score;
    }

    bool ReviewController::reviewInProgress() const {
        return m_reviewInProgress;
    }

    void ReviewController::reviewSolution(const QString &taskText,
                                          const QString &solutionText,
                                          const QString &language,
                                          const QString &difficulty) {
        setFeedbackText(QString());
        setScore(0);
        ++m_requestId;
        cancelReview();

        if (!m_settingsController) {
            setFeedbackText(QStringLiteral("Settings unavailable."));
            return;
        }

        const QString uiLanguage = m_settingsController->uiLanguage().trimmed().isEmpty()
                                       ? QStringLiteral("en")
                                       : m_settingsController->uiLanguage().trimmed();

        if (taskText.trimmed().isEmpty()) {
            setFeedbackText(localized(
                uiLanguage,
                QStringLiteral("Keine Aufgabe vorhanden."),
                QStringLiteral("No task available.")));
            return;
        }

        if (solutionText.trimmed().isEmpty()) {
            setFeedbackText(localized(
                uiLanguage,
                QStringLiteral("Bitte eine Lösung eingeben."),
                QStringLiteral("Please enter a solution.")));
            return;
        }

        const domain::Provider provider = domain::providerFromString(m_settingsController->provider());
        const QString model = m_settingsController->selectedModel().trimmed();
        const QString apiKeyOrUrl = m_settingsController->apiKeyOrUrl().trimmed();

        if (provider == domain::Provider::Unknown) {
            setFeedbackText(localized(
                uiLanguage,
                QStringLiteral("Bitte einen Anbieter auswählen."),
                QStringLiteral("Please select a provider.")));
            return;
        }

        if (model.isEmpty()) {
            setFeedbackText(localized(
                uiLanguage,
                QStringLiteral("Bitte ein Modell auswählen."),
                QStringLiteral("Please select a model.")));
            return;
        }

        if (provider == domain::Provider::Ollama && apiKeyOrUrl.isEmpty()) {
            setFeedbackText(localized(
                uiLanguage,
                QStringLiteral("Bitte die Ollama-IP/URL angeben."),
                QStringLiteral("Please enter the Ollama IP/URL.")));
            return;
        }

        if (provider != domain::Provider::Ollama && apiKeyOrUrl.isEmpty()) {
            setFeedbackText(localized(
                uiLanguage,
                QStringLiteral("Bitte einen API Key angeben."),
                QStringLiteral("Please enter an API key.")));
            return;
        }

        const domain::ReviewRequest request{taskText, solutionText, language, difficulty, uiLanguage};
        const QString systemPrompt = domain::PromptBuilder::buildReviewSystemPrompt(uiLanguage);
        const QString userPrompt = domain::PromptBuilder::buildReviewUserPrompt(request);

        const domain::ProviderSettings settings{provider, apiKeyOrUrl, model, uiLanguage};

        const infrastructure::RequestSpec spec = m_providerClient.buildChatRequest(
            settings, systemPrompt, userPrompt, true);
        if (!spec.ok) {
            setFeedbackText(spec.errorMessage.isEmpty()
                                ? localized(
                                    uiLanguage,
                                    QStringLiteral("Bewertung konnte nicht vorbereitet werden."),
                                    QStringLiteral("Review could not be prepared."))
                                : spec.errorMessage);
            setReviewInProgress(false);
            return;
        }

        QNetworkReply *reply = m_providerClient.postJson(spec);
        if (!reply) {
            setFeedbackText(localized(
                uiLanguage,
                QStringLiteral("Bewertung konnte nicht gestartet werden."),
                QStringLiteral("Review could not be started.")));
            setReviewInProgress(false);
            return;
        }

        m_activeReply = reply;
        setReviewInProgress(true);
        const quint64 requestId = m_requestId;

        connect(reply, &QNetworkReply::finished, this,
                [this, reply, requestId, settings, taskText, solutionText, language, uiLanguage]() {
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
                        setReviewInProgress(false);
                        return;
                    }

                    const QByteArray raw = reply->isOpen() ? reply->readAll() : QByteArray();
                    reply->deleteLater();
                    if (reply == m_activeReply)
                        m_activeReply = nullptr;

                    if (networkError != QNetworkReply::NoError || statusCode >= 400) {
                        QString details = localized(
                                    uiLanguage,
                                    QStringLiteral("Bewertung fehlgeschlagen (%1)."),
                                    QStringLiteral("Review failed (%1)."))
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
                        setFeedbackText(details);
                        setReviewInProgress(false);
                        return;
                    }

                    const auto parsedContent = infrastructure::ProviderParsers::parseContentResponse(
                        settings.provider, raw);
                    if (!parsedContent.ok) {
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
                        setFeedbackText(details);
                        setReviewInProgress(false);
                        return;
                    }

                    const auto parsedReview = infrastructure::ProviderParsers::parseReviewJson(parsedContent.text);

                    QString feedback = parsedReview.ok ? parsedReview.feedback : parsedContent.text.trimmed();
                    int score = parsedReview.ok ? parsedReview.score : 0;

                    const int adjustedScore = domain::ReviewScoringPolicy::adjustScore(
                        taskText, solutionText, language, score);
                    if (adjustedScore < score) {
                        if (isGermanUi(uiLanguage))
                            feedback += QStringLiteral(
                                "\n\nHinweis: Bewertung wurde wegen geringer Relevanz/Qualität konservativer gesetzt.");
                        else
                            feedback += QStringLiteral(
                                "\n\nNote: score was conservatively adjusted due to low relevance/quality.");
                    }

                    setFeedbackText(feedback);
                    setScore(adjustedScore);

                    if (parsedContent.inputTokens > 0 || parsedContent.outputTokens > 0)
                        emit usageReported(parsedContent.inputTokens, parsedContent.outputTokens);

                    setReviewInProgress(false);
                });
    }

    void ReviewController::clearReview() {
        setFeedbackText(QString());
        setScore(0);
    }

    void ReviewController::cancelReview() {
        if (!m_activeReply)
            return;
        m_activeReply->abort();
        setReviewInProgress(false);
    }

    void ReviewController::setFeedbackText(const QString &value) {
        if (m_feedbackText == value)
            return;
        m_feedbackText = value;
        emit feedbackTextChanged();
    }

    void ReviewController::setScore(const int value) {
        if (m_score == value)
            return;
        m_score = value;
        emit scoreChanged();
    }

    void ReviewController::setReviewInProgress(const bool value) {
        if (m_reviewInProgress == value)
            return;
        m_reviewInProgress = value;
        emit reviewInProgressChanged();
    }
}
