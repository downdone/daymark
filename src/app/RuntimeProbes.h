#pragma once
#include <QString>
class QQuickWindow;
class QQmlApplicationEngine;
namespace daymark {
class TaskWorkspace;
class WidgetViewModel;
class WindowChromeController;

// Only instantiated in isolated verification mode. The engine owns timers.
struct RuntimeProbes final {
    QQmlApplicationEngine& m_engine;
    TaskWorkspace& m_workspace;
    WidgetViewModel& m_widget;
    WindowChromeController* m_chrome;
    bool& m_qmlWarnings;
    bool& m_verificationCompleted;
    int& m_verificationPhase;

    bool start(QQuickWindow* mainWindow,QQuickWindow* widgetWindow,const QString& screenshotPath,
               int soakSeconds,const QString& soakReport,const QString& smokeProfile);
    bool startWorkflow(QQuickWindow* mainWindow,QQuickWindow* widgetWindow,const QString& screenshotPath,
                       int soakSeconds,const QString& soakReport,const QString& smokeProfile);
};
}
