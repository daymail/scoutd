#include "wallscout.h"
#include "filewatcher.h"
#include "sysinfo.h"
#include <QSqlDatabase>
#include <QSql>
#include <QSqlQuery>
#include <QSqlError>
#include <QDirIterator>

void WallScope::init(){
    m_dbPath = QDir::homePath() + "/.local/share/quickshell/QML/OfflineStorage/Databases/c05def664dae0985e5984993db2b69a0.sqlite";
    setupDatabase();
    QSqlDatabase db = QSqlDatabase::database("WallwatchConnection");
    if(db.isOpen()){
        SysInfo *sys = new SysInfo(this);
        sys->databaseStash(db);
        const char* wallpath = std::getenv("WALL_DIR");
        QString path = (wallpath && strlen(wallpath) > 0) ? QString::fromUtf8(wallpath) : QDir::homePath() + "/.local/share/wallpapers";
        m_wallDir.setPath(path);
        if(!m_wallDir.exists()) m_wallDir.mkpath(".");
        m_watcher = new QFileSystemWatcher(this);
        m_watcher->addPath(m_wallDir.absolutePath());

        connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, &WallScope::dbUpdate);
        dbUpdate();
    }
}

void WallScope::syncNow(){dbUpdate();}

void WallScope::dbUpdate(){
    QSqlDatabase db = QSqlDatabase::database("WallwatchConnection");
    if(!db.isOpen()) return;
    QSqlQuery checkQuery(db);
    checkQuery.exec("SELECT fpath FROM wallwatchDB");
    while(checkQuery.next()){
        QString path = checkQuery.value(0).toString();
        if(!QFile::exists(path)){
            QSqlQuery del(db);
            del.prepare("DELETE FROM wallwatchDB WHERE fpath = ?");
            del.addBindValue(path);
            del.exec();
        }
    }
    QDirIterator it(m_wallDir.path(), {"*.jpg", "*.png", "*.jpeg", "*.webp", "*.mp4", "*.avi", "*.mkv", "*.mov", "*.webm", "*.gif"}, QDir::Files, QDirIterator::Subdirectories);
    while(it.hasNext()){
        QString fullPath = it.next();
        QSqlQuery existsQuery(db);
        existsQuery.prepare("SELECT 1 FROM wallwatchDB WHERE fpath = ?");
        existsQuery.addBindValue(fullPath);
        existsQuery.exec();
        if(!existsQuery.next()){
            WallInfo info(fullPath);
            if(info.width > 0){
                QSqlQuery ins(db);
                ins.prepare(R"(INSERT OR REPLACE INTO wallwatchDB(item_key, fpath, fname, size, width, height, orientation, video, type) VALUES(:key, :path, :name, :size, :w, :h, :ori, :vid, :type))");
                ins.bindValue(":key", info.generateItemKey());
                ins.bindValue(":path", info.path);
                ins.bindValue(":name", info.name);
                ins.bindValue(":size", info.getHumanReadableSize());
                ins.bindValue(":w", info.width);
                ins.bindValue(":h", info.height);
                ins.bindValue(":ori", info.orientation);
                ins.bindValue(":vid", info.isVideo ? "1": "0");
                ins.bindValue(":type", info.type);
                ins.exec();
            }
        }
    }
}

void WallScope::saveMetadata(const QVariantMap& metadata){
    QSqlDatabase db = QSqlDatabase::database("WallwatchConnection");
    if(!db.isOpen() && !db.open()) return;
    QSqlQuery query(db);
    query.prepare("UPDATE wallwatchDB SET hash=:hash, dom_color=:color, is_dark=:theme, ready_pal=:ready_pal, creation_time=:creation WHERE fpath=:path");
    query.bindValue(":hash", metadata["hash"]);
    query.bindValue(":color", metadata["dom_color"]);
    query.bindValue(":theme", (metadata["preferred_theme"]=="dark"? 1:0));
    query.bindValue(":ready_pal", metadata["dom_color"].toString().isEmpty()?0:1);
    query.bindValue(":path", metadata["wallpaper_path"]);
    query.bindValue(":creation", metadata["creation_time"]);

    if(!query.exec()){
        qCritical() << "[WALLSCOPE] SQL Error: " << query.lastError().text();
        qDebug() << "Values bound:" << query.boundValues().count();
    }
}

void WallScope::setupDatabase(){
    QSqlDatabase db;
    if(QSqlDatabase::contains("WallwatchConnection")){
        db = QSqlDatabase::database("WallwatchConnection");
    }else{
        db = QSqlDatabase::addDatabase("QSQLITE", "WallwatchConnection");
    }
    db.setDatabaseName(m_dbPath);
    db.setConnectOptions("QSQLITE_BUSY_TIMEOUT=5000");
    if(db.open()){
        QSqlQuery query(db);
        query.exec("CREATE TABLE IF NOT EXISTS wallwatchDB(id INTEGER PRIMARY KEY AUTOINCREMENT,item_key TEXT UNIQUE NOT NULL,name TEXT,desc TEXT,tag TEXT,collection TEXT,type TEXT,subtype TEXT,rate INTEGER CHECK(rate >= 0 AND rate <= 5) DEFAULT 0,fpath TEXT,fname TEXT,hash TEXT,size TEXT,thumb TEXT,width INTEGER,height INTEGER,dom_color TEXT,palette TEXT,is_dark INTEGER DEFAULT 0,variant TEXT,ready_pal INTEGER DEFAULT 0,component_name TEXT,video TEXT,orientation TEXT,creation_time INTEGER)");
    }
}
