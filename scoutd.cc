#include <QCoreApplication>
#include <QDBusInterface>
#include <QDebug>
#include <QDBusMetaType>
#include <signal.h>
#include "scoutmanager.h"

#define SERVICE_RUNNING 8

void signal_handler(int sig){
    if(sig==SIGINT || sig==SIGTERM || sig==SIGABRT){
        QCoreApplication::quit();
    }
}

int main(int argc, char *argv[]){
    QCoreApplication daemon(argc, argv);
    daemon.setApplicationName("scout-daemon");
    daemon.setOrganizationName("scoutd");

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGABRT, signal_handler);

    QDBusConnection bus = QDBusConnection::sessionBus();
    if(!bus.registerService("com.scoutd.daemon")){
        qCritical() << "scoutd already running.";
        exit(SERVICE_RUNNING);
    }
    qDBusRegisterMetaType<QVariantMap>();
    ScoutManager *manager = new ScoutManager(&daemon);
    bus.registerObject("/Manager", manager, QDBusConnection::ExportAllSlots);
    manager->loadPlugins();
    return daemon.exec();
}
