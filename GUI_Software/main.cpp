
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QVariant>

#include "backend/AppController.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QCoreApplication::setOrganizationName("BandInABox");
    QCoreApplication::setApplicationName("GUI_Software");

    // Initialize the backend controller
    BIB::AppController appController;

    QQmlApplicationEngine engine;

    // Expose the backend controller to QML
    engine.setInitialProperties({
        {"appController", QVariant::fromValue(&appController)}
    });

    // Exit if the QML application fails to load
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection
        );

    // Load the main QML interface
    engine.loadFromModule("GUI_Software", "Main");

    return QGuiApplication::exec();
}
