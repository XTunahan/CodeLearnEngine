#pragma once

#include <QtGlobal>
#include <QString>

namespace infrastructure {
    struct SettingsData {
        QString provider = QStringLiteral("gemini");
        QString apiKeyOrUrl;
        QString selectedModel;
        QString uiLanguage = QStringLiteral("en");
        QString uiTheme = QStringLiteral("ember");
        qint64 totalInputTokens = 0;
        qint64 totalOutputTokens = 0;
        double priceInputPer1M = 0.0;
        double priceOutputPer1M = 0.0;
    };

    class SettingsRepository {
    public:
        SettingsRepository() = default;

        QString configFilePath() const;

        bool load(SettingsData *outData, QString *errorMessage) const;

        bool save(const SettingsData &data, QString *errorMessage) const;
    };
}
