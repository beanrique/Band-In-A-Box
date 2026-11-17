#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QVariant>

#include "channelcontroller.h"         // Keep your existing controller.
#include "backend/AppController.h"    // New backend bridge.

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("BandInABox");
    QCoreApplication::setApplicationName("GUI_Software");

    ChannelController controller;
    BIB::AppController appController;
    QQmlApplicationEngine engine;

    engine.setInitialProperties({
        {"channelController", QVariant::fromValue(&controller)},
        {"appController", QVariant::fromValue(&appController)}
    });

    QObject::connect(&engine,
                     &QQmlApplicationEngine::objectCreationFailed,
                     &app,
                     []() { QCoreApplication::exit(-1); },
                     Qt::QueuedConnection);

    engine.loadFromModule("GUI_Software", "Main");
    return QGuiApplication::exec();
}
