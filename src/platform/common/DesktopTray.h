#pragma once
#include "ports/TrayPort.h"
#include <QWindow>
#include <QMenu>
#include <QPointer>
#include <QSystemTrayIcon>

namespace daymark {
class DesktopTray final : public QObject {
    Q_OBJECT
public:
    DesktopTray(TrayPort& widget,QWindow* mainWindow,QObject* parent=nullptr);
    bool notify(const QString& title,const QString& message);
    QMenu* contextMenu() {return &m_menu;}
protected:
    bool eventFilter(QObject*,QEvent*) override;
private:
    void refreshIcon();
    TrayPort& m_widget;
    QPointer<QWindow> m_mainWindow;
    QMenu m_menu;
    QSystemTrayIcon m_tray;
};
}
