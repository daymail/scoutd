#pragma once

#include <QObject>
#include <QDBusContext>

class ScoutModule:public QObject, protected QDBusContext{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.scoutd.daemon.Module")

  public:
    explicit ScoutModule(QString name, QObject *parent = nullptr): QObject(parent), m_moduleName(name){}
  public slots:
    void moduleAction(const QString &actionName){
        //do something
    }
    QString getStatus(){
        return QString("Module %1: ACTIVE").arg(m_moduleName);
    }

  private:
    QString m_moduleName;
};
