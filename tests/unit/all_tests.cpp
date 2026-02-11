#include "domain/PromptBuilder.h"
#include "domain/ReviewScoringPolicy.h"
#include "infrastructure/SettingsRepository.h"
#include "presentation/AppController.h"
#include "presentation/ReviewController.h"
#include "presentation/SettingsController.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QStandardPaths>
#include <QtTest/QTest>

namespace {
    QString configPath() {
        infrastructure::SettingsRepository repository;
        return repository.configFilePath();
    }

    bool writeJsonFile(const QString &path, const QJsonObject &obj) {
        QDir dir(QFileInfo(path).absolutePath());
        if (!dir.exists() && !dir.mkpath(QStringLiteral(".")))
            return false;

        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return false;

        const QJsonDocument doc(obj);
        if (file.write(doc.toJson(QJsonDocument::Indented)) == -1)
            return false;

        file.close();
        return true;
    }
}

class CodeLearnEngineTests : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();

    void init();

    void promptBuilder_generationPromptContainsTopic();

    void scoringPolicy_capsNonsenseScore();

    void settingsRepository_roundTrip();

    void settingsRepository_clampsNegativeValues();

    void appController_validatesMissingModel();

    void reviewController_validatesMissingTask();

    void smoke_controllersConstruct();
};

void CodeLearnEngineTests::initTestCase() {
    QStandardPaths::setTestModeEnabled(true);
    QCoreApplication::setApplicationName(QStringLiteral("CodeLearnEngine"));
}

void CodeLearnEngineTests::init() {
    QFile::remove(configPath());
}

void CodeLearnEngineTests::promptBuilder_generationPromptContainsTopic() {
    const domain::GenerationRequest request{
        QStringLiteral("Python"), QStringLiteral("Junior"), QStringLiteral("Arrays"), QStringLiteral("en")
    };
    const QString prompt = domain::PromptBuilder::buildGenerationUserPrompt(request);
    QVERIFY(prompt.contains(QStringLiteral("Arrays"), Qt::CaseInsensitive));
}

void CodeLearnEngineTests::scoringPolicy_capsNonsenseScore() {
    const int score = domain::ReviewScoringPolicy::adjustScore(
        QStringLiteral("Implement a function to sum values"),
        QStringLiteral("aaaaaaa bbbbbbb ccccccc ddddddd"),
        QStringLiteral("Python"),
        95);
    QVERIFY(score <= 20);
}

void CodeLearnEngineTests::settingsRepository_roundTrip() {
    infrastructure::SettingsRepository repository;
    infrastructure::SettingsData data;
    data.provider = QStringLiteral("ollama");
    data.apiKeyOrUrl = QStringLiteral("http://127.0.0.1:11434");
    data.selectedModel = QStringLiteral("gpt-4");
    data.uiLanguage = QStringLiteral("de");
    data.uiTheme = QStringLiteral("ember");
    data.totalInputTokens = 11;
    data.totalOutputTokens = 22;
    data.priceInputPer1M = 1.23;
    data.priceOutputPer1M = 4.56;

    QString saveError;
    QVERIFY(repository.save(data, &saveError));

    infrastructure::SettingsData loaded;
    QString loadError;
    QVERIFY(repository.load(&loaded, &loadError));
    QCOMPARE(loaded.provider, data.provider);
    QCOMPARE(loaded.apiKeyOrUrl, data.apiKeyOrUrl);
    QCOMPARE(loaded.selectedModel, data.selectedModel);
    QCOMPARE(loaded.uiLanguage, data.uiLanguage);
    QCOMPARE(loaded.uiTheme, data.uiTheme);
    QCOMPARE(loaded.totalInputTokens, data.totalInputTokens);
    QCOMPARE(loaded.totalOutputTokens, data.totalOutputTokens);
}

void CodeLearnEngineTests::settingsRepository_clampsNegativeValues() {
    QJsonObject obj;
    obj.insert(QStringLiteral("provider"), QStringLiteral("ollama"));
    obj.insert(QStringLiteral("apiKeyOrUrl"), QStringLiteral("http://127.0.0.1:11434"));
    obj.insert(QStringLiteral("model"), QStringLiteral("gpt-4"));
    obj.insert(QStringLiteral("uiLanguage"), QStringLiteral("en"));
    obj.insert(QStringLiteral("uiTheme"), QStringLiteral("ember"));
    obj.insert(QStringLiteral("totalInputTokens"), -10);
    obj.insert(QStringLiteral("totalOutputTokens"), -20);
    obj.insert(QStringLiteral("priceInputPer1M"), -1.0);
    obj.insert(QStringLiteral("priceOutputPer1M"), -2.0);
    QVERIFY(writeJsonFile(configPath(), obj));

    infrastructure::SettingsRepository repository;
    infrastructure::SettingsData loaded;
    QString error;
    QVERIFY(repository.load(&loaded, &error));
    QCOMPARE(loaded.totalInputTokens, static_cast<qint64>(0));
    QCOMPARE(loaded.totalOutputTokens, static_cast<qint64>(0));
    QVERIFY(loaded.priceInputPer1M >= 0.0);
    QVERIFY(loaded.priceOutputPer1M >= 0.0);
}

void CodeLearnEngineTests::appController_validatesMissingModel() {
    presentation::SettingsController settings;
    settings.setProvider(QStringLiteral("openai"));
    settings.setApiKeyOrUrl(QStringLiteral("key-123"));
    settings.setSelectedModel(QString());

    presentation::AppController app(&settings);
    app.generateTask(QStringLiteral("Python"), QStringLiteral("Junior"), QStringLiteral("Loops"));

    QCOMPARE(app.generatedTaskText(), QStringLiteral("Please select a model."));
}

void CodeLearnEngineTests::reviewController_validatesMissingTask() {
    presentation::SettingsController settings;
    settings.setProvider(QStringLiteral("openai"));
    settings.setApiKeyOrUrl(QStringLiteral("key-123"));
    settings.setSelectedModel(QStringLiteral("gpt-4"));

    presentation::ReviewController review(&settings);
    review.reviewSolution(QString(), QStringLiteral("print('ok')"), QStringLiteral("Python"), QStringLiteral("Junior"));

    QCOMPARE(review.feedbackText(), QStringLiteral("No task available."));
    QCOMPARE(review.score(), 0);
}

void CodeLearnEngineTests::smoke_controllersConstruct() {
    presentation::SettingsController settings;
    presentation::AppController app(&settings);
    presentation::ReviewController review(&settings);

    QVERIFY(!settings.provider().isEmpty());
    QVERIFY(app.generatedTaskText().isEmpty());
    QVERIFY(review.feedbackText().isEmpty());
}

QTEST_APPLESS_MAIN(CodeLearnEngineTests)

#include "all_tests.moc"
