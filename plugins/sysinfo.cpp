#include "sysinfo.h"
#include <qdir.h>
#include <qsqlquery.h>
#include <qsysinfo.h>
#include <qthread.h>
#include <qstring.h>
#include <qstandardpaths.h>
#include <qsqlerror.h>
#include <qdebug.h>
#include <QLocale>
#include <QTimeZone>
#include <QScreen>
#include <QProcess>

SysInfo::SysInfo(QObject *parent): QObject(parent){}

bool SysInfo::createTable(QSqlDatabase &db) {
    QSqlQuery query(db);
    return query.exec("CREATE TABLE IF NOT EXISTS sysDB (key TEXT PRIMARY KEY, value TEXT)");
}

void SysInfo::databaseStash(QSqlDatabase &db){
    if(!db.isOpen()){
        qCritical() << "Database not open in SysInfo!";
        return;
    }
    if(!createTable(db)){
        qCritical() << "Failed to create sysDB table:" << db.lastError().text();
        return;
    }
    QVariantMap info = gatherStaticInfo();
    QSqlQuery query(db);
    db.transaction();

    for(auto it=info.constBegin(); it != info.constEnd(); ++it){
        query.prepare("INSERT OR REPLACE INTO sysDB(key, value) VALUES (:key, :value)");
        query.bindValue(":key", it.key());
        query.bindValue(":value", it.value());
        if(!query.exec()){
            qWarning() << "Failed to stash key" << it.key() << ":" << query.lastError().text();
        }
    }
    if(db.commit()){
        qDebug() << "[SYSINFO] System information stashed successfully.";
    }
}

QVariantMap SysInfo::gatherStaticInfo(){
    QVariantMap info;
    info["os_pretty"] = QSysInfo::prettyProductName();
    info["architecture"] = QSysInfo::currentCpuArchitecture();
    info["kernel_type"] = QSysInfo::kernelType();
    info["kernel_version"] = QSysInfo::kernelVersion();
    info["cpu_cores"] = QString::number(QThread::idealThreadCount());
    info["session_type"] = qgetenv("XDG_SESSION_TYPE");
    info["desktop_env"] = qgetenv("XDG_CURRENT_DESKTOP");
    info["path_home"] = QDir::homePath();
    info["path_config"] = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    info["path_cache"]  = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    info["path_documents"] = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    info["path_desktop"] = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    info["path_downloads"] = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    info["path_music"] = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
    info["username"] = qgetenv("USER");
    info["timezone"] = QTimeZone::systemTimeZoneId();
    info["cpu_model"] = getCpuModel();
    info["gpu"] = getGpuInfo();
    info["ram"] = getTotalRam();
    info["screen_resolution"] = getViaCommand("screen_resolution", "xrandr | grep '*' | awk '{print $1}'");
    info["primary_monitor"] = getViaCommand("primary_monitor", "xrandr --current | grep 'connected' | head -1 | awk '{print $1}'");
    return info;
    //TODO: add if necessary: refresh_rate, color_depth, scaling_factor etc...
}

QString SysInfo::getViaCommand(const QString &name, const QString &cmd){
    QProcess proc;
    proc.start("/bin/sh", QStringList() << "-c" << cmd);
    if(!proc.waitForFinished()){
        return QString("[SYSINFO]: Error finding %1").arg(name);
    }
    QString output = QString::fromLocal8Bit(proc.readAllStandardOutput()).trimmed();
    return output.isEmpty() ? QString("Unkown command for ").arg(name) : output;
}

QString SysInfo::getCpuModel() {
    QProcess proc;
    proc.start("lscpu");

    if (!proc.waitForFinished()) {
        return "Unknown CPU";
    }
    QString output = QString::fromLocal8Bit(proc.readAllStandardOutput());
    QStringList lines = output.split('\n');
    for (const QString &line : lines) {
        if (line.contains("Model name", Qt::CaseInsensitive)) {
            QString model = line.section(':', 1).trimmed();
            if (!model.isEmpty()) {
                return model;
            }
        }
    }
    return "Unknown CPU (Not found in lscpu)";
}

QString SysInfo::getGpuInfo(){
    if (QDir("/sys/module/i915").exists()) return "Intel Graphics";
    if (QDir("/sys/module/nvidia").exists()) return "NVIDIA";
    if (QDir("/sys/module/amdgpu").exists()) return "AMD Radeon";
    return "Unknown GPU";
}

QString SysInfo::getTotalRam(){
    QFile file("/proc/meminfo");
    if(file.open(QIODevice::ReadOnly | QIODevice::Text)){
        QTextStream in(&file);
        QString line = in.readLine();
        if(line.startsWith("MemTotal")){
            long kb = line.split(" ", Qt::SkipEmptyParts).at(1).toLong();
            return QString("%1 GB").arg(qRound(kb / 1024.0 / 1024.0));
        }
    }
    return "Unknown RAM";
}
