#include "domain/ReviewScoringPolicy.h"

#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QtGlobal>

namespace {
    int clampScore(const int score) {
        return qBound(0, score, 100);
    }

    bool looksCodeLike(const QString &text) {
        static const QRegularExpression codeMarker(
            QStringLiteral(
                R"((\{|\}|;|=>|\bdef\b|\bclass\b|\bfunction\b|\breturn\b|\bif\b|\bfor\b|\bwhile\b|#include|import\s+\w+|\blet\b|\bconst\b|\bvar\b))"),
            QRegularExpression::CaseInsensitiveOption);
        return codeMarker.match(text).hasMatch();
    }

    bool looksLikeNonsense(const QString &text) {
        const QString trimmed = text.trimmed();
        if (trimmed.isEmpty() || trimmed.size() < 20)
            return true;

        int alphaNum = 0;
        int letters = 0;
        int vowels = 0;
        int maxRepeatRun = 1;
        int currentRun = 1;
        QChar prev;
        for (const QChar c: trimmed) {
            if (c.isLetterOrNumber())
                ++alphaNum;
            if (c.isLetter()) {
                ++letters;
                const QChar lower = c.toLower();
                if (lower == QLatin1Char('a') || lower == QLatin1Char('e') ||
                    lower == QLatin1Char('i') || lower == QLatin1Char('o') ||
                    lower == QLatin1Char('u') || lower == QLatin1Char('y') ||
                    lower == QChar(0x00E4) || lower == QChar(0x00F6) ||
                    lower == QChar(0x00FC)) {
                    ++vowels;
                }
            }
            if (!prev.isNull() && c == prev) {
                ++currentRun;
                maxRepeatRun = qMax(maxRepeatRun, currentRun);
            } else {
                currentRun = 1;
            }
            prev = c;
        }

        if (alphaNum < 12 || maxRepeatRun >= 8)
            return true;

        if (letters > 0) {
            const double vowelRatio = static_cast<double>(vowels) / static_cast<double>(letters);
            if (vowelRatio < 0.18 || vowelRatio > 0.80)
                return true;
        }

        static const QRegularExpression wordRegex(QStringLiteral(R"(\b[A-Za-z]{3,}\b)"));
        QRegularExpressionMatchIterator it = wordRegex.globalMatch(trimmed);
        int wordCount = 0;
        QHash<QString, int> frequencies;
        while (it.hasNext()) {
            const QString word = it.next().captured(0).toLower();
            ++wordCount;
            ++frequencies[word];
        }

        if (wordCount >= 6) {
            int maxWordFreq = 0;
            for (auto iter = frequencies.constBegin(); iter != frequencies.constEnd(); ++iter)
                maxWordFreq = qMax(maxWordFreq, iter.value());
            if (maxWordFreq * 2 >= wordCount)
                return true;
        }

        return false;
    }

    QSet<QString> extractKeywords(const QString &text) {
        static const QRegularExpression wordRegex(QStringLiteral(R"(\b[A-Za-z]{4,}\b)"));
        static const QSet<QString> stopWords = {
            QStringLiteral("this"), QStringLiteral("that"), QStringLiteral("with"), QStringLiteral("from"),
            QStringLiteral("have"), QStringLiteral("your"), QStringLiteral("into"), QStringLiteral("about"),
            QStringLiteral("eine"), QStringLiteral("einer"), QStringLiteral("eines"), QStringLiteral("dieser"),
            QStringLiteral("diese"), QStringLiteral("dieses"), QStringLiteral("oder"), QStringLiteral("aber"),
            QStringLiteral("thema"), QStringLiteral("task"), QStringLiteral("code"), QStringLiteral("solution")
        };

        QSet<QString> result;
        QRegularExpressionMatchIterator it = wordRegex.globalMatch(text.toLower());
        while (it.hasNext()) {
            const QString word = it.next().captured(0);
            if (!stopWords.contains(word))
                result.insert(word);
        }
        return result;
    }

    double keywordOverlapRatio(const QString &taskText, const QString &solutionText) {
        const QSet<QString> taskWords = extractKeywords(taskText);
        const QSet<QString> solutionWords = extractKeywords(solutionText);
        if (taskWords.isEmpty() || solutionWords.isEmpty())
            return 0.0;

        int hitCount = 0;
        for (const QString &word: taskWords) {
            if (solutionWords.contains(word))
                ++hitCount;
        }
        return static_cast<double>(hitCount) / static_cast<double>(taskWords.size());
    }
}

namespace domain {
    int ReviewScoringPolicy::adjustScore(const QString &taskText,
                                         const QString &solutionText,
                                         const QString &language,
                                         int rawScore) {
        int score = clampScore(rawScore);
        const QString task = taskText.trimmed();
        const QString solution = solutionText.trimmed();
        const QString lang = language.trimmed().toLower();

        if (solution.isEmpty())
            return 0;

        if (looksLikeNonsense(solution))
            score = qMin(score, 8);

        if (solution.size() < 40)
            score = qMin(score, 15);

        const bool taskLikelyNeedsCode =
                !lang.isEmpty() ||
                task.contains(QStringLiteral("code"), Qt::CaseInsensitive) ||
                task.contains(QStringLiteral("implement"), Qt::CaseInsensitive) ||
                task.contains(QStringLiteral("funktion"), Qt::CaseInsensitive) ||
                task.contains(QStringLiteral("algorithm"), Qt::CaseInsensitive);

        if (taskLikelyNeedsCode && !looksCodeLike(solution))
            score = qMin(score, 25);

        const double overlap = keywordOverlapRatio(task, solution);
        if (overlap < 0.08)
            score = qMin(score, 20);
        else if (overlap < 0.15)
            score = qMin(score, 35);

        return clampScore(score);
    }
}
