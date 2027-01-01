#pragma once
#include "domain/Task.h"
#include <QObject>
#include <QJsonObject>
#include <QVariantMap>
#include <functional>

namespace daymark {
// Controllers depend on asynchronous commands, never on UI rows or SQL.
class TelemetryPort : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    using Completion=std::function<void(Result<QJsonObject>)>;
    virtual bool ready() const=0;
    virtual QString databasePath() const=0;
    virtual QString view() const=0;
    virtual QString scope() const=0;
    virtual bool telemetryEnabled() const=0;
    virtual void disableTelemetry()=0;
    virtual void setTelemetryState(const QVariantMap&)=0;
    virtual void telemetryExecute(const QString&,const QString&,const QJsonObject&,Completion)=0;
signals:
    void navigationChanged();
};

class AccountPort : public TelemetryPort {
    Q_OBJECT
public:
    using TelemetryPort::TelemetryPort;
    virtual bool busy() const=0;
    virtual bool syncApplyPaused() const=0;
    virtual void setSyncState(const QVariantMap&)=0;
    virtual void syncExecute(const QString&,const QJsonObject&,Completion)=0;
    virtual void switchSyncDatabase(const QString&,std::function<void(Result<void>)>)=0;
signals:
    void readyChanged();
    void syncActionRequested(const QString& action,const QVariantMap& values);
    void localMutationCommitted();
};
}
