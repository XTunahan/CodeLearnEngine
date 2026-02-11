#pragma once

#include "domain/Types.h"

#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;
class QNetworkReply;

namespace infrastructure {
    struct RequestSpec {
        bool ok = false;
        QString errorMessage;
        QUrl url;
        QList<QPair<QByteArray, QByteArray> > headers;
        QJsonObject body;
    };

    class ProviderClient {
    public:
        explicit ProviderClient(QNetworkAccessManager *networkAccess);

        RequestSpec buildChatRequest(const domain::ProviderSettings &settings,
                                     const QString &systemPrompt,
                                     const QString &userPrompt,
                                     bool includeSystemPrompt) const;

        QNetworkReply *postJson(const RequestSpec &spec) const;

    private:
        QNetworkAccessManager *m_network = nullptr;
    };
}
