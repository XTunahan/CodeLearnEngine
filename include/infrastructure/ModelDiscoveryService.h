#pragma once

#include "domain/Types.h"

#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;

namespace infrastructure {
    class ModelDiscoveryService {
    public:
        explicit ModelDiscoveryService(QNetworkAccessManager *networkAccess);

        QNetworkReply *fetchModels(domain::Provider provider,
                                   const QString &apiKeyOrUrl,
                                   const QString &uiLanguage,
                                   QString *errorMessage) const;

        QStringList parseModels(domain::Provider provider, const QByteArray &raw) const;

    private:
        QNetworkAccessManager *m_network = nullptr;
    };
}
