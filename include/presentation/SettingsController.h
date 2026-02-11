#pragma once

#include "infrastructure/ModelDiscoveryService.h"
#include "infrastructure/SettingsRepository.h"

#include <QObject>
#include <QPointer>
#include <QScopedPointer>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;

namespace presentation {
    class SettingsController : public QObject {
        Q_OBJECT
        Q_PROPERTY(QString provider READ provider WRITE setProvider NOTIFY providerChanged)
        Q_PROPERTY(QString apiKeyOrUrl READ apiKeyOrUrl WRITE setApiKeyOrUrl NOTIFY apiKeyOrUrlChanged)
        Q_PROPERTY(QStringList availableModels READ availableModels NOTIFY availableModelsChanged)
        Q_PROPERTY(QString selectedModel READ selectedModel WRITE setSelectedModel NOTIFY selectedModelChanged)
        Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
        Q_PROPERTY(QString uiLanguage READ uiLanguage WRITE setUiLanguage NOTIFY uiLanguageChanged)
        Q_PROPERTY(QString uiTheme READ uiTheme WRITE setUiTheme NOTIFY uiThemeChanged)
        Q_PROPERTY(qint64 totalInputTokens READ totalInputTokens NOTIFY statsChanged)
        Q_PROPERTY(qint64 totalOutputTokens READ totalOutputTokens NOTIFY statsChanged)
        Q_PROPERTY(double priceInputPer1M READ priceInputPer1M WRITE setPriceInputPer1M NOTIFY statsChanged)
        Q_PROPERTY(double priceOutputPer1M READ priceOutputPer1M WRITE setPriceOutputPer1M NOTIFY statsChanged)
        Q_PROPERTY(double totalCost READ totalCost NOTIFY statsChanged)

    public:
        explicit SettingsController(QObject *parent = nullptr);

        QString provider() const;

        void setProvider(const QString &provider);

        QString apiKeyOrUrl() const;

        void setApiKeyOrUrl(const QString &value);

        QStringList availableModels() const;

        QString selectedModel() const;

        void setSelectedModel(const QString &model);

        QString statusMessage() const;

        QString uiLanguage() const;

        void setUiLanguage(const QString &value);

        QString uiTheme() const;

        void setUiTheme(const QString &value);

        qint64 totalInputTokens() const;

        qint64 totalOutputTokens() const;

        double priceInputPer1M() const;

        void setPriceInputPer1M(double value);

        double priceOutputPer1M() const;

        void setPriceOutputPer1M(double value);

        double totalCost() const;

        Q_INVOKABLE void load();

        Q_INVOKABLE bool save();

        Q_INVOKABLE void saveAndValidate();

        Q_INVOKABLE void refreshModels();

        Q_INVOKABLE void addUsage(int inputTokens, int outputTokens);

        Q_INVOKABLE void resetStats();

    signals:
        void providerChanged();

        void apiKeyOrUrlChanged();

        void availableModelsChanged();

        void selectedModelChanged();

        void statusMessageChanged();

        void uiLanguageChanged();

        void uiThemeChanged();

        void statsChanged();

    private:
        QString m_provider = QStringLiteral("gemini");
        QString m_apiKeyOrUrl;
        QStringList m_availableModels;
        QString m_selectedModel;
        QString m_statusMessage;
        QString m_uiLanguage = QStringLiteral("en");
        QString m_uiTheme = QStringLiteral("ember");

        qint64 m_totalInputTokens = 0;
        qint64 m_totalOutputTokens = 0;
        double m_priceInputPer1M = 0.0;
        double m_priceOutputPer1M = 0.0;

        QNetworkAccessManager *m_network = nullptr;
        QScopedPointer<infrastructure::ModelDiscoveryService> m_modelDiscovery;
        infrastructure::SettingsRepository m_repository;
        quint64 m_requestId = 0;
        QPointer<QNetworkReply> m_activeReply;

        void setAvailableModels(const QStringList &models);

        void setStatusMessage(const QString &message);

        void persistSilently();
    };
}
