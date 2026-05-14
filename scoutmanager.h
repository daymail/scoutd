#pragma once
#include <QObject>
#include <QDBusObjectPath>
#include <QDBusConnection>
#include <qdbusextratypes.h>
#include <QDir>
#include <QPluginLoader>
#include "plugins/scoutinterface.h"
#include "scoutmodule.h"

class ScoutManager:public QObject{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.scoutd.daemon.Manager")

  public:
    explicit ScoutManager(QObject *parent = nullptr): QObject(parent){}

  public slots:
    QDBusObjectPath getModule(const QString &name){
        if(m_modules.contains(name)){
            return m_modules[name];
        }
        ScoutModule *newMod = new ScoutModule(name, this);
        QString pathString = QString("/Modules/%1").arg(name);
        QDBusConnection::sessionBus().registerObject(pathString, newMod, QDBusConnection::ExportAllSlots);
        QDBusObjectPath path(pathString);
        m_modules.insert(name, path);
        return path;
    }
    void loadPlugins(){
        QDir pluginsDir("/usr/lib/scoutd/modules/");
        for(QString fileName: pluginsDir.entryList(QDir::Files)){
            QPluginLoader loader(pluginsDir.absoluteFilePath(fileName));
            QObject *plugin = loader.instance();
            if(plugin){
                ScoutInterface *interface = qobject_cast<ScoutInterface *>(plugin);
                if(interface){
                    QString name = interface->moduleName();
                    QString path = "/Modules/" + name;
                    QDBusConnection::sessionBus().registerObject(path, plugin, QDBusConnection::ExportAllSlots | QDBusConnection::ExportScriptableSlots);
                    m_modules.insert(name, QDBusObjectPath(path));
                    interface->init();
                }else{
                qCritical() << "Failed to cast plugin to 'ScoutInterface'. Check Q_INTERFACES macro.";
                }
            }
        }
    }
  private:
    QMap<QString, QDBusObjectPath> m_modules;
};
