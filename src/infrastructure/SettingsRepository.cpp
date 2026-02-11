#include "infrastructure/SettingsRepository.h"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#if __has_include(<qt6keychain/keychain.h>)
#include <qt6keychain/keychain.h>
#elif __has_include(<qtkeychain/keychain.h>)
#include <qtkeychain/keychain.h>
#else
#include <keychain.h>
#endif

namespace infrastructure {
    namespace {
        QString normalizedProvider(const QString &provider) {
            return provider.trimmed().toLower();
        }

        bool providerUsesKeychain(const QString &provider) {
            return normalizedProvider(provider) != QLatin1String("ollama");
        }

        QString keychainServiceName() {
            const QString appName = QCoreApplication::applicationName().trimmed();
            return appName.isEmpty() ? QStringLiteral("CodeLearnEngine") : appName;
        }

        QString keychainEntryName(const QString &provider) {
            return QStringLiteral("provider/%1").arg(normalizedProvider(provider));
        }

        bool readProviderSecret(const QString &provider, QString *outSecret, QString *errorMessage) {
            if (!outSecret)
                return false;

            QKeychain::ReadPasswordJob job(keychainServiceName());
            job.setAutoDelete(false);
            job.setInsecureFallback(false);
            job.setKey(keychainEntryName(provider));

            QEventLoop loop;
            QObject::connect(&job, &QKeychain::Job::finished, &loop, &QEventLoop::quit);
            job.start();
            loop.exec();

            if (job.error() == QKeychain::NoError) {
                *outSecret = job.textData();
                return true;
            }

            if (job.error() == QKeychain::EntryNotFound) {
                outSecret->clear();
                return true;
            }

            if (errorMessage)
                *errorMessage = QStringLiteral("Could not read API key from system keychain.");
            return false;
        }

        bool writeProviderSecret(const QString &provider, const QString &secret, QString *errorMessage) {
            QKeychain::WritePasswordJob job(keychainServiceName());
            job.setAutoDelete(false);
            job.setInsecureFallback(false);
            job.setKey(keychainEntryName(provider));
            job.setTextData(secret);

            QEventLoop loop;
            QObject::connect(&job, &QKeychain::Job::finished, &loop, &QEventLoop::quit);
            job.start();
            loop.exec();

            if (job.error() == QKeychain::NoError)
                return true;

            if (errorMessage)
                *errorMessage = QStringLiteral("Could not store API key in system keychain.");
            return false;
        }
    }

    QString SettingsRepository::configFilePath() const {
        const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
        const QString configDir = baseDir.isEmpty()
                                      ? QDir::cleanPath(QDir::homePath() + QLatin1String("/CodeLearnEngine"))
                                      : baseDir;
        return QDir::cleanPath(configDir + QLatin1String("/config.local.json"));
    }

    bool SettingsRepository::load(SettingsData *outData, QString *errorMessage) const {
        if (!outData)
            return false;

        const QString path = configFilePath();
        QFile file(path);
        if (!file.exists())
            return false;

        if (!file.open(QIODevice::ReadOnly)) {
            if (errorMessage)
                *errorMessage = QStringLiteral("Could not open config file for reading.");
            return false;
        }

        const QByteArray raw = file.readAll();
        file.close();

        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            if (errorMessage)
                *errorMessage = QStringLiteral("Config file contains invalid JSON.");
            return false;
        }

        const QJsonObject obj = doc.object();
        outData->provider = obj.value(QStringLiteral("provider")).toString(QStringLiteral("gemini"));
        outData->selectedModel = obj.value(QStringLiteral("model")).toString();
        outData->uiLanguage = obj.value(QStringLiteral("uiLanguage")).toString(QStringLiteral("en"));
        outData->uiTheme = obj.value(QStringLiteral("uiTheme")).toString(QStringLiteral("ember"));
        outData->totalInputTokens = qMax<qint64>(
            0, static_cast<qint64>(obj.value(QStringLiteral("totalInputTokens")).toDouble()));
        outData->totalOutputTokens = qMax<qint64>(
            0, static_cast<qint64>(obj.value(QStringLiteral("totalOutputTokens")).toDouble()));
        outData->priceInputPer1M = qMax(0.0, obj.value(QStringLiteral("priceInputPer1M")).toDouble());
        outData->priceOutputPer1M = qMax(0.0, obj.value(QStringLiteral("priceOutputPer1M")).toDouble());

        if (outData->uiLanguage.isEmpty())
            outData->uiLanguage = QStringLiteral("en");
        if (outData->uiTheme.isEmpty())
            outData->uiTheme = QStringLiteral("ember");
        if (outData->provider.isEmpty())
            outData->provider = QStringLiteral("gemini");

        if (providerUsesKeychain(outData->provider)) {
            QString secret;
            if (!readProviderSecret(outData->provider, &secret, errorMessage))
                return false;
            outData->apiKeyOrUrl = secret;
        } else {
            outData->apiKeyOrUrl = obj.value(QStringLiteral("apiKeyOrUrl")).toString();
        }

        return true;
    }

    bool SettingsRepository::save(const SettingsData &data, QString *errorMessage) const {
        if (providerUsesKeychain(data.provider)) {
            if (!writeProviderSecret(data.provider, data.apiKeyOrUrl, errorMessage))
                return false;
        }

        const QString path = configFilePath();

        QDir dir(QFileInfo(path).absolutePath());
        if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
            if (errorMessage)
                *errorMessage = QStringLiteral("Could not create config directory.");
            return false;
        }

        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            if (errorMessage)
                *errorMessage = QStringLiteral("Could not open config file for writing.");
            return false;
        }

        QJsonObject obj;
        obj.insert(QStringLiteral("provider"), data.provider);
        if (!providerUsesKeychain(data.provider))
            obj.insert(QStringLiteral("apiKeyOrUrl"), data.apiKeyOrUrl);
        obj.insert(QStringLiteral("model"), data.selectedModel);
        obj.insert(QStringLiteral("uiLanguage"), data.uiLanguage);
        obj.insert(QStringLiteral("uiTheme"), data.uiTheme);
        obj.insert(QStringLiteral("totalInputTokens"), static_cast<double>(data.totalInputTokens));
        obj.insert(QStringLiteral("totalOutputTokens"), static_cast<double>(data.totalOutputTokens));
        obj.insert(QStringLiteral("priceInputPer1M"), data.priceInputPer1M);
        obj.insert(QStringLiteral("priceOutputPer1M"), data.priceOutputPer1M);

        const QJsonDocument doc(obj);
        if (file.write(doc.toJson(QJsonDocument::Indented)) == -1) {
            if (errorMessage)
                *errorMessage = QStringLiteral("Could not write config file.");
            return false;
        }

        if (!file.commit()) {
            if (errorMessage)
                *errorMessage = QStringLiteral("Could not write config file.");
            return false;
        }

        QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        return true;
    }
}
