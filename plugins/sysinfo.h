#pragma once
#include <QSqlDatabase>
#include <QVariantMap>
#include <QString>
#include <QTextStream>

class SysInfo: public QObject{
    Q_OBJECT
  public:
    explicit SysInfo(QObject *parent = nullptr);
    void databaseStash(QSqlDatabase &db);
    QString getCpuModel();
    QString getTotalRam();
    QString getGpuInfo();
    QString getResolution();
    QString getPrimaryMonitor();
    QString getViaCommand(const QString &name, const QString &cmd);
  private:
    QVariantMap gatherStaticInfo();
    bool createTable(QSqlDatabase &db);
};


