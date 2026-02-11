#include "infrastructure/ProviderParsers.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

namespace {
    int clampScore(const int score) {
        return qBound(0, score, 100);
    }
}

namespace infrastructure {
    ParsedContentResponse
    ProviderParsers::parseContentResponse(const domain::Provider provider, const QByteArray &raw) {
        ParsedContentResponse parsed;

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject())
            return parsed;

        const QJsonObject root = doc.object();

        if (provider == domain::Provider::OpenAi || provider == domain::Provider::OpenRouter) {
            const QJsonArray choices = root.value(QStringLiteral("choices")).toArray();
            if (choices.isEmpty())
                return parsed;

            const QJsonObject message = choices.first().toObject().value(QStringLiteral("message")).toObject();
            parsed.text = message.value(QStringLiteral("content")).toString();
            const QJsonObject usage = root.value(QStringLiteral("usage")).toObject();
            parsed.inputTokens = usage.value(QStringLiteral("prompt_tokens")).toInt();
            parsed.outputTokens = usage.value(QStringLiteral("completion_tokens")).toInt();
            parsed.ok = !parsed.text.isEmpty();
            return parsed;
        }

        if (provider == domain::Provider::Gemini) {
            const QJsonArray candidates = root.value(QStringLiteral("candidates")).toArray();
            if (candidates.isEmpty())
                return parsed;

            const QJsonObject content = candidates.first().toObject().value(QStringLiteral("content")).toObject();
            const QJsonArray parts = content.value(QStringLiteral("parts")).toArray();
            QStringList texts;
            for (const QJsonValue &value: parts) {
                const QString partText = value.toObject().value(QStringLiteral("text")).toString();
                if (!partText.isEmpty())
                    texts.append(partText);
            }

            parsed.text = texts.join(QString());
            const QJsonObject usage = root.value(QStringLiteral("usageMetadata")).toObject();
            const int promptTokens = usage.value(QStringLiteral("promptTokenCount")).toInt();
            const int candidateTokens = usage.value(QStringLiteral("candidatesTokenCount")).toInt();
            const int totalTokens = usage.value(QStringLiteral("totalTokenCount")).toInt();
            parsed.inputTokens = promptTokens;
            if (candidateTokens > 0)
                parsed.outputTokens = candidateTokens;
            else if (totalTokens > 0 && promptTokens > 0)
                parsed.outputTokens = qMax(0, totalTokens - promptTokens);

            parsed.ok = !parsed.text.isEmpty();
            return parsed;
        }

        if (provider == domain::Provider::Ollama) {
            const QJsonObject message = root.value(QStringLiteral("message")).toObject();
            parsed.text = message.value(QStringLiteral("content")).toString();
            parsed.inputTokens = root.value(QStringLiteral("prompt_eval_count")).toInt();
            parsed.outputTokens = root.value(QStringLiteral("eval_count")).toInt();
            parsed.ok = !parsed.text.isEmpty();
            return parsed;
        }

        return parsed;
    }

    ParsedReviewResponse ProviderParsers::parseReviewJson(const QString &text) {
        ParsedReviewResponse parsed;

        QString jsonText = text.trimmed();
        if (jsonText.startsWith(QStringLiteral("```"))) {
            const int start = jsonText.indexOf('{');
            const int end = jsonText.lastIndexOf('}');
            if (start >= 0 && end > start)
                jsonText = jsonText.mid(start, end - start + 1);
        }

        if (!jsonText.startsWith('{')) {
            const int start = jsonText.indexOf('{');
            const int end = jsonText.lastIndexOf('}');
            if (start >= 0 && end > start)
                jsonText = jsonText.mid(start, end - start + 1);
        }

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(jsonText.toUtf8(), &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject())
            return parsed;

        const QJsonObject obj = doc.object();
        parsed.feedback = obj.value(QStringLiteral("feedback")).toString();
        parsed.score = obj.value(QStringLiteral("score")).toInt();
        parsed.isNonsense = obj.value(QStringLiteral("isNonsense")).toBool(false);
        if (parsed.isNonsense)
            parsed.score = qMin(parsed.score, 10);
        parsed.score = clampScore(parsed.score);
        parsed.ok = !parsed.feedback.isEmpty();
        return parsed;
    }

    QString ProviderParsers::clipResponseBody(const QByteArray &raw, const int maxChars) {
        if (raw.isEmpty())
            return QString();
        return QString::fromUtf8(raw).trimmed().left(maxChars);
    }

    QStringList ProviderParsers::parseModelList(const domain::Provider provider, const QByteArray &raw) {
        QStringList models;

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(raw, &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject())
            return models;

        const QJsonObject root = doc.object();

        if (provider == domain::Provider::OpenAi || provider == domain::Provider::OpenRouter) {
            const QJsonArray data = root.value(QStringLiteral("data")).toArray();
            for (const QJsonValue &value: data) {
                const QString id = value.toObject().value(QStringLiteral("id")).toString();
                if (!id.isEmpty())
                    models.append(id);
            }
        } else if (provider == domain::Provider::Gemini) {
            const QJsonArray data = root.value(QStringLiteral("models")).toArray();
            for (const QJsonValue &value: data) {
                const QString name = value.toObject().value(QStringLiteral("name")).toString();
                if (!name.isEmpty())
                    models.append(name);
            }
        } else if (provider == domain::Provider::Ollama) {
            const QJsonArray data = root.value(QStringLiteral("models")).toArray();
            for (const QJsonValue &value: data) {
                const QString name = value.toObject().value(QStringLiteral("name")).toString();
                if (!name.isEmpty())
                    models.append(name);
            }
        }

        models.removeDuplicates();
        models.sort();
        return models;
    }
}
