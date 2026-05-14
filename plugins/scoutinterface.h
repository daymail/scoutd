#pragma once
#include <QObject>
#include <QString>

class ScoutInterface{
  public:
    virtual QString moduleName() const = 0;
    virtual void init() = 0;
    virtual ~ScoutInterface() = default;
};
#define ScoutInterface_iid "com.scoutd.ScoutInterface"
Q_DECLARE_INTERFACE(ScoutInterface, ScoutInterface_iid);

