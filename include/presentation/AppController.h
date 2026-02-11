#pragma once

#include "infrastructure/ProviderClient.h"

#include <QObject>
#include <QPointer>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

namespace presentation {
    class SettingsController;

    class AppController : public QObject {
        Q_OBJECT
        Q_PROPERTY(QString generatedTaskText READ generatedTaskText NOTIFY generatedTaskTextChanged)
        Q_PROPERTY(int inputTokens READ inputTokens NOTIFY inputTokensChanged)
        Q_PROPERTY(int outputTokens READ outputTokens NOTIFY outputTokensChanged)
        Q_PROPERTY(bool isRequestRunning READ isRequestRunning NOTIFY isRequestRunningChanged)

    public:
        explicit AppController(SettingsController *settingsController, QObject *parent = nullptr);

        QString generatedTaskText() const;

        int inputTokens() const;

        int outputTokens() const;

        bool isRequestRunning() const;

        Q_INVOKABLE void generateTask(const QString &language,
                                      const QString &level,
                                      const QString &topic);

        Q_INVOKABLE void cancelRequest();

    signals:
        void generatedTaskTextChanged();

        void inputTokensChanged();

        void outputTokensChanged();

        void isRequestRunningChanged();

        void usageReported(int inputTokens, int outputTokens);

    private:
        SettingsController *m_settingsController = nullptr;
        QNetworkAccessManager *m_network = nullptr;
        infrastructure::ProviderClient m_providerClient;

        QString m_generatedTaskText;
        int m_inputTokens = 0;
        int m_outputTokens = 0;
        bool m_isRequestRunning = false;
        quint64 m_requestId = 0;
        QPointer<QNetworkReply> m_activeReply;

        void setGeneratedTaskText(const QString &text);

        void setInputTokens(int value);

        void setOutputTokens(int value);

        void setRequestRunning(bool value);
    };
}
