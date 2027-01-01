#include "RuntimeProbes.h"
#include "models/TaskWorkspace.h"
#include "models/WidgetViewModel.h"
#include "platform/common/WindowChrome.h"
#include <QQmlApplicationEngine>
#include "Ux34SmokeProbe.h"
#include "Ux35SmokeProbe.h"
#include "Ux37SmokeProbe.h"
#include "Ux38SmokeProbe.h"
#include "TimeInputSmokeProbe.h"
#include "WidgetWorkflowProbe.h"
#include "WidgetPointerSmokeProbe.h"
#include "ObjectAuditProbe.h"
#include "PickerLifecycleProbe.h"
#include "ChromeSmokeProbe.h"
#include "Ux39SmokeProbe.h"
#include "Ux71SmokeProbe.h"
#include "Ux75SmokeProbe.h"
#include "Ux76SmokeProbe.h"
#include "SoakRunner.h"
#include <QElapsedTimer>

#include <QCoreApplication>
#include <QDebug>
#include <QGuiApplication>
#include <QMessageBox>
#include <QQmlError>
#include <QQmlContext>
#include <QQmlIncubator>
#include <QQuickWindow>
#include <QQuickItem>
#include <QTimer>
#include <QElapsedTimer>
#include <QDir>
#include <QStandardPaths>
#include <QKeyEvent>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QSet>
#include <QPointer>
#include <QIcon>
#include <atomic>
#ifdef Q_OS_MACOS
#include "platform/macos/SmokeActivation.h"
#endif

namespace daymark {
bool RuntimeProbes::start(QQuickWindow* mainWindow,QQuickWindow* widgetWindow,const QString& screenshotPath,
                           int soakSeconds,const QString& soakReport,const QString& smokeProfile)
{
    if(smokeProfile==QStringLiteral("update-preflight")){
        // A hidden Win32 preflight is intentionally not exposed to the desktop.
        // It verifies QML/plugin/SQL resources; actual frame readiness is required
        // by RestrictedUpdate before commit, not inferred from this headless probe.
        auto* ready=new QTimer(&m_engine);ready->setInterval(50);
        QObject::connect(ready,&QTimer::timeout,&m_engine,[this]{if(m_workspace.ready() && !m_workspace.busy()){m_verificationCompleted=true;QCoreApplication::exit(m_qmlWarnings?3:0);}});ready->start();
        QTimer::singleShot(25000,&m_engine,[]{QCoreApplication::exit(3);});return true;
    }
    if((smokeProfile==QStringLiteral("title-bar") || smokeProfile==QStringLiteral("title-layout"))) {
        const bool layoutOnly=smokeProfile==QStringLiteral("title-layout");
        auto test=std::make_shared<ChromeSmokeProbe>(m_workspace,*m_chrome,mainWindow,screenshotPath,layoutOnly);
        auto* timer=new QTimer(&m_engine);timer->setInterval(240);
        QObject::connect(timer,&QTimer::timeout,&m_engine,[this,test,timer]{const auto result=test->advance();timer->setInterval(test->intervalMs());if(result.isEmpty())return;timer->stop();if(result=="DONE"){m_verificationCompleted=true;qInfo()<<"PASS: CHROME01/02 native title bar, layout and settings user flow";QCoreApplication::exit(m_qmlWarnings?3:0);}else{qCritical()<<result;QCoreApplication::exit(3);}});
        timer->start();QTimer::singleShot(layoutOnly ? 45000 : 30000,&m_engine,[]{QCoreApplication::exit(3);});return true;
    }
    if(smokeProfile==QStringLiteral("calendar-lifecycle")) {
        auto* calendar=mainWindow->findChild<QQuickWindow*>(QStringLiteral("desktopCalendarWindow"));
        if(!calendar)return false;
        auto phase=std::make_shared<int>(0);
        auto retired=std::make_shared<QPointer<QObject>>();
        auto* timer=new QTimer(&m_engine);timer->setInterval(50);
        QObject::connect(timer,&QTimer::timeout,&m_engine,[this,calendar,phase,retired,timer]{
            if(!m_workspace.ready() || m_workspace.busy())return;
            auto fail=[timer]{timer->stop();qCritical()<<"Calendar lifetime did not retire its content safely";QCoreApplication::exit(3);};
            const int cycle=*phase/3,step=*phase%3;
            if(cycle==16){timer->stop();if(m_qmlWarnings){qCritical()<<"Calendar lifetime produced QML warnings";QCoreApplication::exit(3);return;}m_verificationCompleted=true;qInfo()<<"PASS: 16 month/week/day/year rapid/painted unload cases with no stale context";QCoreApplication::exit(0);return;}
            if(step==0){
                m_workspace.setTextScale((cycle/2)%2 ? 2 : 1);
                const QStringList modes={"month","week","day","year"};
                if(!m_workspace.setPreference("desktopCalendarScale",modes.at(cycle/4))){fail();return;}
                if(!m_workspace.setPreference("desktopCalendarVisible",true)){fail();return;}
                *retired=calendar->property("page").value<QObject*>();
                if(!*retired){fail();return;}
                // Alternate cancellation before queued projection timers and
                // cancellation after a real delegate/render pass.
                if(cycle%2==0)m_workspace.setPreference("desktopCalendarVisible",false);
            }else if(step==1 && cycle%2){
                if(cycle/4==1 || cycle/4==2){
                    auto* timeline=calendar->findChild<QObject*>(QStringLiteral("calendarTimeline"));
                    if(!timeline){fail();return;}
                    // Exercise the upstream var clearing before the Loader's
                    // descendant geometry and repeaters have retired.
                    if(!timeline->setProperty("timeline",QVariant())){fail();return;}
                }
                calendar->grabWindow();
                if(auto* incubator=m_engine.incubationController())incubator->incubateFor(5);
                auto* page=calendar->property("page").value<QObject*>();
                if(!page || !QMetaObject::invokeMethod(page,"prepareForUnload") ||
                   !QMetaObject::invokeMethod(page,"prepareForUnload")){fail();return;}
                if(!m_workspace.setPreference("desktopCalendarVisible",false)){fail();return;}
            }else if(step==2){
                if(auto* incubator=m_engine.incubationController())incubator->incubateFor(5);
                if(calendar->isVisible() || calendar->property("page").value<QObject*>() || *retired){fail();return;}
            }
            ++*phase;
        });
        timer->start();QTimer::singleShot(25000,&m_engine,[]{QCoreApplication::exit(3);});return true;
    }
    if(smokeProfile==QStringLiteral("picker-lifecycle")) {
        auto test=std::make_shared<PickerLifecycleProbe>(m_engine,m_workspace,mainWindow,screenshotPath);
        auto* timer=new QTimer(&m_engine);timer->setInterval(400);
        QObject::connect(timer,&QTimer::timeout,&m_engine,[this,test,timer]{const auto result=test->advance();if(result.isEmpty())return;timer->stop();if(result=="DONE"){m_verificationCompleted=true;qInfo()<<"PASS: OBJ01 lazy picker lifecycle";QCoreApplication::exit(m_qmlWarnings?3:0);}else{qCritical()<<result;QCoreApplication::exit(3);}});
        timer->start();QTimer::singleShot(15000,&m_engine,[]{QCoreApplication::exit(3);});return true;
    }
    if(smokeProfile==QStringLiteral("object-audit")) {
        auto test=std::make_shared<ObjectAuditProbe>(m_engine,m_workspace,m_widget,mainWindow,screenshotPath);
        auto* timer=new QTimer(&m_engine);timer->setInterval(150);
        QObject::connect(timer,&QTimer::timeout,&m_engine,[this,test,timer]{const auto result=test->advance();if(result.isEmpty())return;timer->stop();if(result=="DONE"){m_verificationCompleted=true;qInfo()<<"PASS: MEM03 isolated object lifecycle audit";QCoreApplication::exit(m_qmlWarnings?3:0);}else{qCritical()<<result;QCoreApplication::exit(3);}});
        timer->start();QTimer::singleShot(75000,&m_engine,[]{QCoreApplication::exit(3);});return true;
    }
    if(smokeProfile==QStringLiteral("widget-pointer")) {
        auto test=std::make_shared<WidgetPointerSmokeProbe>(m_widget,widgetWindow);
        auto* timer=new QTimer(&m_engine);timer->setInterval(250);
        QObject::connect(timer,&QTimer::timeout,&m_engine,[this,test,timer]{const auto result=test->advance();if(result.isEmpty())return;timer->stop();if(result=="DONE"){m_verificationCompleted=true;qInfo()<<"PASS: WID08 actual QML Mini click and pointer routing";QCoreApplication::exit(m_qmlWarnings?3:0);}else{qCritical()<<result;QCoreApplication::exit(3);}});
        timer->start();QTimer::singleShot(10000,&m_engine,[]{QCoreApplication::exit(3);});return true;
    }
    if(smokeProfile==QStringLiteral("widget-workflow")) {
        auto test=std::make_shared<WidgetWorkflowProbe>(m_workspace,m_widget,mainWindow,widgetWindow,screenshotPath);
        auto* timer=new QTimer(&m_engine);timer->setInterval(200);
        QObject::connect(timer,&QTimer::timeout,&m_engine,[this,test,timer]{const auto result=test->advance();if(result.isEmpty())return;timer->stop();if(result=="DONE"){
                if(auto* controller=m_engine.incubationController();controller && controller->incubatingObjectCount()>0){
                    controller->incubateFor(5);timer->start();return;
                }
                m_verificationCompleted=true;qInfo()<<"PASS: unified widget workflows";QCoreApplication::exit(m_qmlWarnings?3:0);
            }else{qCritical()<<result;QCoreApplication::exit(3);}});
        timer->start();QTimer::singleShot(25000,&m_engine,[]{QCoreApplication::exit(3);});return true;
    }
    if(smokeProfile==QStringLiteral("time-input")) {
        auto test=std::make_shared<TimeInputSmokeProbe>(m_workspace,m_widget,mainWindow,widgetWindow,screenshotPath);
        auto* timer=new QTimer(&m_engine);timer->setInterval(150);
        QObject::connect(timer,&QTimer::timeout,&m_engine,[this,test,timer]{const auto result=test->advance();if(result.isEmpty())return;timer->stop();if(result=="DONE"){m_verificationCompleted=true;qInfo()<<"PASS: TIME01 actual QML preview/ignore/manual/IME/failure/widget/scaling";QCoreApplication::exit(m_qmlWarnings?3:0);}else{qCritical()<<result;QCoreApplication::exit(3);}});
        timer->start();QTimer::singleShot(25000,&m_engine,[]{QCoreApplication::exit(3);});return true;
    }
    return startWorkflow(mainWindow,widgetWindow,screenshotPath,soakSeconds,soakReport,smokeProfile);
}
}
