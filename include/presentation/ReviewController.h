#pragma once

#include "infrastructure/ProviderClient.h"

#include <QObject>
#include <QPointer>

class QNetworkAccessManager;
class QNetworkReply;

namespace presentation {
    class SettingsController;

    class ReviewController : public QObject {
        Q_OBJECT
        Q_PROPERTY(QString feedbackText READ feedbackText NOTIFY feedbackTextChanged)
        Q_PROPERTY(int score READ score NOTIFY scoreChanged)
        Q_PROPERTY(bool reviewInProgress READ reviewInProgress NOTIFY reviewInProgressChanged)

    public:
        explicit ReviewController(SettingsController *settingsController, QObject *parent = nullptr);

        QString feedbackText() const;

        int score() const;

        bool reviewInProgress() const;

        Q_INVOKABLE void reviewSolution(const QString &taskText,
                                        const QString &solutionText,
                                        const QString &language,
                                        const QString &difficulty);

        Q_INVOKABLE void clearReview();

        Q_INVOKABLE void cancelReview();

    signals:
        void feedbackTextChanged();

        void scoreChanged();

        void reviewInProgressChanged();

        void usageReported(int inputTokens, int outputTokens);

    private:
        SettingsController *m_settingsController = nullptr;
        QNetworkAccessManager *m_network = nullptr;
        infrastructure::ProviderClient m_providerClient;

        QString m_feedbackText;
        int m_score = 0;
        bool m_reviewInProgress = false;
        quint64 m_requestId = 0;
        QPointer<QNetworkReply> m_activeReply;

        void setFeedbackText(const QString &value);

        void setScore(int value);

        void setReviewInProgress(bool value);
    };
}
