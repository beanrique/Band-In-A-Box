#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include "channelcontroller.h"
#include <QVariant>
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    ChannelController controller;

    engine.setInitialProperties({
        {"channelController", QVariant::fromValue(&controller)}
    });
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("GUI_Software", "Main");
    return QGuiApplication::exec();
}
