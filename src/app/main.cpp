#include "presentation/AppController.h"
#include "presentation/ReviewController.h"
#include "presentation/SettingsController.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>
#include <QtGlobal>

int main(int argc, char *argv[]) {
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QGuiApplication app(argc, argv);

    presentation::SettingsController settingsController;
    settingsController.load();

    presentation::AppController appController(&settingsController);
    presentation::ReviewController reviewController(&settingsController);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("settingsController"), &settingsController);
    engine.rootContext()->setContextProperty(QStringLiteral("appController"), &appController);
    engine.rootContext()->setContextProperty(QStringLiteral("reviewController"), &reviewController);

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    engine.loadFromModule(QStringLiteral("CodeLearnEngine"), QStringLiteral("MainWindow"));
#else
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/CodeLearnEngine/qml/screens/MainWindow.qml")));
#endif

    if (engine.rootObjects().isEmpty()) {
        engine.load(QUrl(QStringLiteral("qrc:/qt/qml/CodeLearnEngine/qml/screens/MainWindow.qml")));
    }

    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}
