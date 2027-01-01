#pragma once
#include <QObject>
namespace daymark {
class TrayPort : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual bool visible() const=0;
    virtual bool clickThrough() const=0;
    virtual bool trayAvailable() const=0;
    virtual bool setVisible(bool)=0;
    virtual bool setClickThrough(bool)=0;
    virtual void setTrayAvailable(bool)=0;
    virtual void resetPosition()=0;
signals:
    void configurationRequested();
    void openMainRequested();
    void stateChanged();
};
}
