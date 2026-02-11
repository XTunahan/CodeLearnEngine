#pragma once

#include <QString>

namespace domain {
    class ReviewScoringPolicy {
    public:
        static int adjustScore(const QString &taskText,
                               const QString &solutionText,
                               const QString &language,
                               int rawScore);
    };
}
