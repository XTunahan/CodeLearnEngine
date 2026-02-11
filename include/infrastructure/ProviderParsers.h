#pragma once

#include "domain/Types.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace infrastructure {
    struct ParsedContentResponse {
        bool ok = false;
        QString text;
        int inputTokens = 0;
        int outputTokens = 0;
    };

    struct ParsedReviewResponse {
        bool ok = false;
        QString feedback;
        int score = 0;
        bool isNonsense = false;
    };

    class ProviderParsers {
    public:
        static ParsedContentResponse parseContentResponse(domain::Provider provider, const QByteArray &raw);

        static ParsedReviewResponse parseReviewJson(const QString &text);

        static QString clipResponseBody(const QByteArray &raw, int maxChars = 2000);

        static QStringList parseModelList(domain::Provider provider, const QByteArray &raw);
    };
}
