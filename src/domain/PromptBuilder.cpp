#include "domain/PromptBuilder.h"

namespace domain {
    QString PromptBuilder::buildGenerationSystemPrompt(const QString &uiLanguage) {
        if (uiLanguage == QLatin1String("de")) {
            return QStringLiteral(
                "Du bist ein erfahrener Programmiertrainer. "
                "Erstelle eine klare, praxisnahe Aufgabe ohne Lösung. "
                "Formuliere knapp, aber eindeutig.");
        }

        return QStringLiteral(
            "You are an experienced programming coach. "
            "Create a clear, practical task without a solution. "
            "Be concise but unambiguous.");
    }

    QString PromptBuilder::buildGenerationUserPrompt(const GenerationRequest &request) {
        const bool isDe = request.uiLanguage == QLatin1String("de");
        const QString language = request.language.trimmed();
        const QString difficulty = request.difficulty.trimmed();
        const QString topic = request.topic.trimmed();

        QString prompt;
        if (isDe) {
            if (!language.isEmpty() && !difficulty.isEmpty())
                prompt = QStringLiteral("Erstelle eine Programmieraufgabe in %1 auf %2-Niveau.").arg(
                    language, difficulty);
            else if (!language.isEmpty())
                prompt = QStringLiteral("Erstelle eine Programmieraufgabe in %1.").arg(language);
            else
                prompt = QStringLiteral("Erstelle eine Programmieraufgabe in einer beliebigen Programmiersprache.");

            if (!topic.isEmpty())
                prompt += QStringLiteral(" Thema: %1.").arg(topic);
            return prompt;
        }

        if (!language.isEmpty() && !difficulty.isEmpty())
            prompt = QStringLiteral("Create a programming task in %1 at %2 level.").arg(language, difficulty);
        else if (!language.isEmpty())
            prompt = QStringLiteral("Create a programming task in %1.").arg(language);
        else
            prompt = QStringLiteral("Create a programming task in any programming language.");

        if (!topic.isEmpty())
            prompt += QStringLiteral(" Topic: %1.").arg(topic);
        return prompt;
    }

    QString PromptBuilder::buildReviewSystemPrompt(const QString &uiLanguage) {
        if (uiLanguage == QLatin1String("de")) {
            return QStringLiteral(
                "Du bist ein strenger, aber fairer Code-Reviewer. "
                "Bewerte ausschließlich anhand der Aufgabe und ignoriere irrelevante Texte. "
                "Unsinn, Fülltext oder themenfremde Antworten müssen sehr niedrig bewertet werden (0-15). "
                "Nutze diese Rubrik: Korrektheit 50%, Vollständigkeit 25%, Relevanz 15%, Codequalität 10%. "
                "Hohe Punkte nur bei klar nachvollziehbarer, weitgehend korrekter Lösung.");
        }

        return QStringLiteral(
            "You are a strict but fair code reviewer. "
            "Evaluate only against the task and ignore irrelevant text. "
            "Nonsense, filler, or off-topic answers must receive a very low score (0-15). "
            "Use this rubric: correctness 50%, completeness 25%, relevance 15%, code quality 10%. "
            "High scores are allowed only for clearly correct and substantial solutions.");
    }

    QString PromptBuilder::buildReviewUserPrompt(const ReviewRequest &request) {
        const bool isDe = request.uiLanguage == QLatin1String("de");

        QString prompt;
        if (isDe) {
            prompt = QStringLiteral(
                        "Bewerte die Lösung und gib eine Punktzahl von 0 bis 100. "
                        "Antworte ausschließlich als JSON mit den Schlüsseln "
                        "\"score\" (int), \"feedback\" (string), \"correctness\" (int), "
                        "\"completeness\" (int), \"relevance\" (int), \"codeQuality\" (int), "
                        "\"isNonsense\" (bool). Keine weiteren Texte.\n\n"
                        "Wenn die Lösung unbrauchbar, unsinnig oder klar am Thema vorbei ist, "
                        "setze score <= 15 und isNonsense=true.\n\n"
                        "Aufgabe:\n%1\n\nLösung:\n%2\n")
                    .arg(request.taskText.trimmed(), request.solutionText.trimmed());
            if (!request.language.trimmed().isEmpty())
                prompt += QStringLiteral("\nSprache: %1.").arg(request.language.trimmed());
            if (!request.difficulty.trimmed().isEmpty())
                prompt += QStringLiteral("\nSchwierigkeit: %1.").arg(request.difficulty.trimmed());
            return prompt;
        }

        prompt = QStringLiteral(
                    "Evaluate the solution and give a score from 0 to 100. "
                    "Respond only as JSON with keys "
                    "\"score\" (int), \"feedback\" (string), \"correctness\" (int), "
                    "\"completeness\" (int), \"relevance\" (int), \"codeQuality\" (int), "
                    "\"isNonsense\" (bool). No other text.\n\n"
                    "If the solution is unusable, nonsense, or off-topic, set score <= 15 and isNonsense=true.\n\n"
                    "Task:\n%1\n\nSolution:\n%2\n")
                .arg(request.taskText.trimmed(), request.solutionText.trimmed());
        if (!request.language.trimmed().isEmpty())
            prompt += QStringLiteral("\nLanguage: %1.").arg(request.language.trimmed());
        if (!request.difficulty.trimmed().isEmpty())
            prompt += QStringLiteral("\nDifficulty: %1.").arg(request.difficulty.trimmed());
        return prompt;
    }
}
