#include "presentation/SettingsController.h"
#include "domain/Types.h"
#include "infrastructure/ModelDiscoveryService.h"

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
    SettingsController::SettingsController(QObject *parent)
        : QObject(parent) {
        m_network = new QNetworkAccessManager(this);
        m_modelDiscovery.reset(new infrastructure::ModelDiscoveryService(m_network));
    }

    QString SettingsController::provider() const {
        return m_provider;
    }

    void SettingsController::setProvider(const QString &providerValue) {
        const QString normalized = providerValue.trimmed().toLower();
        if (normalized == m_provider)
            return;

        m_provider = normalized.isEmpty() ? QStringLiteral("gemini") : normalized;
        if (m_provider == QLatin1String("ollama") && m_apiKeyOrUrl.trimmed().isEmpty()) {
            m_apiKeyOrUrl = QStringLiteral("http://127.0.0.1:11434");
            emit apiKeyOrUrlChanged();
        }

        setAvailableModels({});
        setSelectedModel(QString());
        setStatusMessage(QString());
        emit providerChanged();
    }

    QString SettingsController::apiKeyOrUrl() const {
        return m_apiKeyOrUrl;
    }

    void SettingsController::setApiKeyOrUrl(const QString &value) {
        if (m_apiKeyOrUrl == value)
            return;
        m_apiKeyOrUrl = value;
        setStatusMessage(QString());
        emit apiKeyOrUrlChanged();
    }

    QStringList SettingsController::availableModels() const {
        return m_availableModels;
    }

    QString SettingsController::selectedModel() const {
        return m_selectedModel;
    }

    void SettingsController::setSelectedModel(const QString &model) {
        if (m_selectedModel == model)
            return;
        m_selectedModel = model;
        emit selectedModelChanged();
    }

    QString SettingsController::statusMessage() const {
        return m_statusMessage;
    }

    QString SettingsController::uiLanguage() const {
        return m_uiLanguage;
    }

    void SettingsController::setUiLanguage(const QString &value) {
        const QString normalized = value.isEmpty() ? QStringLiteral("en") : value;
        if (m_uiLanguage == normalized)
            return;
        m_uiLanguage = normalized;
        emit uiLanguageChanged();
        persistSilently();
    }

    QString SettingsController::uiTheme() const {
        return m_uiTheme;
    }

    void SettingsController::setUiTheme(const QString &value) {
        const QString normalized = value.isEmpty() ? QStringLiteral("ember") : value;
        if (m_uiTheme == normalized)
            return;
        m_uiTheme = normalized;
        emit uiThemeChanged();
        persistSilently();
    }

    qint64 SettingsController::totalInputTokens() const {
        return m_totalInputTokens;
    }

    qint64 SettingsController::totalOutputTokens() const {
        return m_totalOutputTokens;
    }

    double SettingsController::priceInputPer1M() const {
        return m_priceInputPer1M;
    }

    void SettingsController::setPriceInputPer1M(const double value) {
        const double clamped = qMax(0.0, value);
        if (qFuzzyCompare(m_priceInputPer1M + 1.0, clamped + 1.0))
            return;
        m_priceInputPer1M = clamped;
        emit statsChanged();
        persistSilently();
    }

    double SettingsController::priceOutputPer1M() const {
        return m_priceOutputPer1M;
    }

    void SettingsController::setPriceOutputPer1M(const double value) {
        const double clamped = qMax(0.0, value);
        if (qFuzzyCompare(m_priceOutputPer1M + 1.0, clamped + 1.0))
            return;
        m_priceOutputPer1M = clamped;
        emit statsChanged();
        persistSilently();
    }

    double SettingsController::totalCost() const {
        const double inCost = (static_cast<double>(m_totalInputTokens) / 1000000.0) * m_priceInputPer1M;
        const double outCost = (static_cast<double>(m_totalOutputTokens) / 1000000.0) * m_priceOutputPer1M;
        return inCost + outCost;
    }

    void SettingsController::load() {
        infrastructure::SettingsData data;
        QString error;
        if (m_repository.load(&data, &error)) {
            setProvider(data.provider);
            setApiKeyOrUrl(data.apiKeyOrUrl);
            setSelectedModel(data.selectedModel);

            m_uiLanguage = data.uiLanguage;
            emit uiLanguageChanged();

            m_uiTheme = data.uiTheme;
            emit uiThemeChanged();

            m_totalInputTokens = qMax<qint64>(0, data.totalInputTokens);
            m_totalOutputTokens = qMax<qint64>(0, data.totalOutputTokens);
            m_priceInputPer1M = qMax(0.0, data.priceInputPer1M);
            m_priceOutputPer1M = qMax(0.0, data.priceOutputPer1M);
            emit statsChanged();

            return;
        }

        if (m_provider == QLatin1String("ollama") && m_apiKeyOrUrl.trimmed().isEmpty())
            setApiKeyOrUrl(QStringLiteral("http://127.0.0.1:11434"));

        if (!error.isEmpty())
            setStatusMessage(error);
    }

    bool SettingsController::save() {
        infrastructure::SettingsData data;
        data.provider = m_provider;
        data.apiKeyOrUrl = m_apiKeyOrUrl;
        data.selectedModel = m_selectedModel;
        data.uiLanguage = m_uiLanguage;
        data.uiTheme = m_uiTheme;
        data.totalInputTokens = m_totalInputTokens;
        data.totalOutputTokens = m_totalOutputTokens;
        data.priceInputPer1M = m_priceInputPer1M;
        data.priceOutputPer1M = m_priceOutputPer1M;

        QString error;
        const bool ok = m_repository.save(data, &error);
        if (!ok && !error.isEmpty())
            setStatusMessage(error);
        return ok;
    }

    void SettingsController::saveAndValidate() {
        if (save())
            refreshModels();
    }

    void SettingsController::refreshModels() {
        ++m_requestId;

        if (m_activeReply) {
            m_activeReply->abort();
            m_activeReply->deleteLater();
            m_activeReply = nullptr;
        }

        const domain::Provider providerEnum = domain::providerFromString(m_provider);
        const QString uiLanguage = m_uiLanguage.trimmed().isEmpty() ? QStringLiteral("en") : m_uiLanguage.trimmed();
        if (providerEnum == domain::Provider::Unknown) {
            setStatusMessage(localized(
                uiLanguage,
                QStringLiteral("Bitte zuerst einen Anbieter wählen."),
                QStringLiteral("Please select a provider first.")));
            setAvailableModels({});
            return;
        }

        if (m_apiKeyOrUrl.trimmed().isEmpty()) {
            if (providerEnum == domain::Provider::Ollama)
                setStatusMessage(localized(
                    uiLanguage,
                    QStringLiteral("Bitte eine Ollama-IP/URL angeben."),
                    QStringLiteral("Please enter an Ollama IP/URL.")));
            else
                setStatusMessage(localized(
                    uiLanguage,
                    QStringLiteral("Bitte einen API Key angeben."),
                    QStringLiteral("Please enter an API key.")));
            setAvailableModels({});
            return;
        }

        if (providerEnum == domain::Provider::Ollama)
            setStatusMessage(localized(
                uiLanguage,
                QStringLiteral("Prüfe Ollama-Verbindung..."),
                QStringLiteral("Checking Ollama connection...")));
        else
            setStatusMessage(localized(
                uiLanguage,
                QStringLiteral("Validiere Zugangsdaten..."),
                QStringLiteral("Validating credentials...")));

        QString error;
        QNetworkReply *reply = m_modelDiscovery->fetchModels(
            providerEnum, m_apiKeyOrUrl.trimmed(), uiLanguage, &error);
        if (!reply) {
            setStatusMessage(error.isEmpty()
                                 ? localized(
                                     uiLanguage,
                                     QStringLiteral("Anfrage konnte nicht gestartet werden."),
                                     QStringLiteral("Request could not be started."))
                                 : error);
            setAvailableModels({});
            return;
        }

        m_activeReply = reply;
        const quint64 requestId = m_requestId;

        connect(reply, &QNetworkReply::finished, this, [this, reply, requestId, providerEnum, uiLanguage]() {
            if (requestId != m_requestId) {
                reply->deleteLater();
                return;
            }

            const int statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QNetworkReply::NetworkError networkError = reply->error();

            if (networkError == QNetworkReply::OperationCanceledError) {
                reply->deleteLater();
                if (reply == m_activeReply)
                    m_activeReply = nullptr;
                return;
            }

            const QByteArray raw = reply->isOpen() ? reply->readAll() : QByteArray();
            reply->deleteLater();
            if (reply == m_activeReply)
                m_activeReply = nullptr;

            if (networkError != QNetworkReply::NoError || statusCode >= 400) {
                if (providerEnum == domain::Provider::Ollama)
                    setStatusMessage(localized(
                        uiLanguage,
                        QStringLiteral("Ollama nicht erreichbar oder URL ungültig."),
                        QStringLiteral("Ollama is unreachable or URL is invalid.")));
                else
                    setStatusMessage(localized(
                        uiLanguage,
                        QStringLiteral("Zugangsdaten ungültig oder Server nicht erreichbar."),
                        QStringLiteral("Credentials are invalid or server is unreachable.")));
                setAvailableModels({});
                return;
            }

            const QStringList models = m_modelDiscovery->parseModels(providerEnum, raw);
            if (models.isEmpty()) {
                setStatusMessage(localized(
                    uiLanguage,
                    QStringLiteral("Keine Modelle gefunden."),
                    QStringLiteral("No models found.")));
                setAvailableModels({});
                return;
            }

            setAvailableModels(models);
            if (providerEnum == domain::Provider::Ollama)
                setStatusMessage(localized(
                    uiLanguage,
                    QStringLiteral("Ollama-Verbindung erfolgreich."),
                    QStringLiteral("Ollama connection successful.")));
            else
                setStatusMessage(localized(
                    uiLanguage,
                    QStringLiteral("Zugangsdaten gültig."),
                    QStringLiteral("Credentials are valid.")));

            if (!models.contains(m_selectedModel))
                setSelectedModel(models.first());

            save();
        });
    }

    void SettingsController::addUsage(const int inputTokens, const int outputTokens) {
        if (inputTokens <= 0 && outputTokens <= 0)
            return;

        m_totalInputTokens += qMax(0, inputTokens);
        m_totalOutputTokens += qMax(0, outputTokens);
        emit statsChanged();
        persistSilently();
    }

    void SettingsController::resetStats() {
        m_totalInputTokens = 0;
        m_totalOutputTokens = 0;
        emit statsChanged();
        persistSilently();
    }

    void SettingsController::setAvailableModels(const QStringList &models) {
        if (m_availableModels == models)
            return;
        m_availableModels = models;
        emit availableModelsChanged();
    }

    void SettingsController::setStatusMessage(const QString &message) {
        if (m_statusMessage == message)
            return;
        m_statusMessage = message;
        emit statusMessageChanged();
    }

    void SettingsController::persistSilently() {
        QString ignoredError;
        infrastructure::SettingsData data;
        data.provider = m_provider;
        data.apiKeyOrUrl = m_apiKeyOrUrl;
        data.selectedModel = m_selectedModel;
        data.uiLanguage = m_uiLanguage;
        data.uiTheme = m_uiTheme;
        data.totalInputTokens = m_totalInputTokens;
        data.totalOutputTokens = m_totalOutputTokens;
        data.priceInputPer1M = m_priceInputPer1M;
        data.priceOutputPer1M = m_priceOutputPer1M;
        m_repository.save(data, &ignoredError);
    }
}
