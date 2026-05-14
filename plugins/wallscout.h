#include <QSqlDatabase>
#include <QVariantMap>
#include "scoutinterface.h"
#include <QDir>
#include <QFileSystemWatcher>

class WallScope: public QObject, public ScoutInterface{
    Q_OBJECT
    Q_INTERFACES(ScoutInterface)
    Q_CLASSINFO("D-Bus Interface", "com.scoutd.daemon.Module")
    Q_PLUGIN_METADATA(IID ScoutInterface_iid)

  public:
    explicit WallScope(QObject *parent = nullptr) : QObject(parent) {}
    QString moduleName() const override{return "wallwatch";}
    void init() override;
    void dbUpdate();
    void setupDatabase();
  public slots:
    void syncNow();
    void saveMetadata(const QVariantMap& metadata);
  private:
    QString m_dbPath;
    QDir m_wallDir;
    QFileSystemWatcher* m_watcher;
};

