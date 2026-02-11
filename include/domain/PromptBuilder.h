#pragma once

#include "domain/Types.h"

#include <QString>

namespace domain {
    class PromptBuilder {
    public:
        static QString buildGenerationSystemPrompt(const QString &uiLanguage);

        static QString buildGenerationUserPrompt(const GenerationRequest &request);

        static QString buildReviewSystemPrompt(const QString &uiLanguage);

        static QString buildReviewUserPrompt(const ReviewRequest &request);
    };
}
