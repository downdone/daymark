#include "AppRuntime.h"
#include "RuntimeProbes.h"
#include "ObjectAuditProbe.h"
#include "update/qt/StartupUpdateGate.h"
#include "update/qt/UpdateController.h"
#include "persistence/SqliteDatabase.h"
#include "sync/Coordinator.h"
#include "diagnostics/RuntimeLog.h"
#include "platform/common/TelemetryMetrics.h"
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
AppRuntime::AppRuntime()=default;
AppRuntime::~AppRuntime()=default;
namespace {
void activateSmokeWindow(QQuickWindow* window)
{
#ifdef Q_OS_MACOS
    if(QGuiApplication::platformName()==QStringLiteral("cocoa")) {
        activateMacSmokeWindow(window);
        return;
    }
#endif
    window->requestActivate();
}
}

bool AppRuntime::start(bool smokeTest, const QString& dataDirectory, const QString& screenshotPath,int soakSeconds,const QString& soakReport,const QString& smokeProfile,StartupUpdateGate* updateGate)
{
    auto firstFrameClock=std::make_shared<QElapsedTimer>();firstFrameClock->start();
    const bool restricted=updateGate && updateGate->restricted();
    QString directory=dataDirectory;
    if(smokeTest) {
        m_temporaryData=std::make_unique<QTemporaryDir>();
        if(!m_temporaryData->isValid())return false;
        directory=m_temporaryData->path();
    } else if(directory.isEmpty()) directory=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if(directory.isEmpty()){diagnostics::event("startup","directory.unavailable",{},"error");return false;}
    m_startup=std::make_unique<StartupController>(smokeTest?QDir(directory).filePath(QStringLiteral("startup-test.ini")):QString());
    const bool startupProbe=smokeTest && qgetenv("DAYMARK_SMOKE_UI_SLICE")=="startup-silent";
    if(startupProbe && !m_startup->setHideMainWindow(true))return false;
    const bool autoStart=QCoreApplication::arguments().contains(QStringLiteral("--autostart"));
    if(!smokeTest && !restricted)m_startup->refreshRegistration();
    const auto outcome=m_instance.acquire(directory,!autoStart);
    if(outcome==SingleInstance::Outcome::ActivatedExisting) {diagnostics::event("startup","instance.activated_existing");m_startupExitCode=0;return false;}
    if(outcome==SingleInstance::Outcome::Failed) {
        diagnostics::event("startup","instance.acquire_failed",{},"error");
        if(!smokeTest)QMessageBox::critical(nullptr,QObject::tr("Daymark 无法启动"),QObject::tr("无法锁定数据目录或激活现有实例。请检查目录权限，并确认已有Daymark能响应。未打开数据库。"));
        return false;
    }
    if(restricted){
        const auto active=sync::ProfileIndex(directory).activePath();
        const auto checked=SqliteDatabase::probeForUpdate(active);
        if(!checked.ok()){diagnostics::event("update","database.probe_failed",{{"error_key",checked.error.key}},"error");m_startupExitCode=40;return false;}
        const QDir profiles(QDir(directory).filePath(QStringLiteral("profiles")));
        for(const auto& info:profiles.entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot)){
            if(info.isSymLink() || !SqliteDatabase::probeForUpdate(QDir(info.absoluteFilePath()).filePath(QStringLiteral("daymark.sqlite"))).ok()){m_startupExitCode=40;return false;}
        }
    }
    QObject::connect(&m_engine, &QQmlEngine::warnings, &m_engine,
                     [this](const QList<QQmlError>&) { m_qmlWarnings = true; });
    auto lastFailure=std::make_shared<QString>();
    auto wasReady=std::make_shared<bool>(false);
    QObject::connect(&m_workspace,&TaskWorkspace::stateChanged,&m_engine,[this,lastFailure,wasReady]{
        const auto key=m_workspace.errorKey();if(key!=*lastFailure){*lastFailure=key;if(!key.isEmpty())diagnostics::event("workspace","operation.failed",{{"error_key",key}},"warning");}
        if(m_workspace.ready()!=*wasReady){*wasReady=m_workspace.ready();diagnostics::event("workspace","readiness.changed",{{"ready",*wasReady}});}
    });
    QObject::connect(&m_widget,&WidgetViewModel::errorChanged,&m_engine,[this]{if(!m_widget.errorText().isEmpty())diagnostics::event("window","operation.failed",{{"message",m_widget.errorText()}},"warning");});

    m_updates=std::make_unique<UpdateController>(directory,smokeTest);
    m_chrome=std::make_unique<WindowChromeController>(QDir(directory).filePath(QStringLiteral("ui.ini")),!restricted);
    if(smokeTest && smokeProfile==QStringLiteral("object-audit") && !ObjectAuditProbe::seedFixture(QDir(directory).filePath("daymark.sqlite")))return false;
    m_engine.setInitialProperties({{QStringLiteral("windowChrome"),QVariant::fromValue(m_chrome.get())},{QStringLiteral("startupController"),QVariant::fromValue(m_startup.get())},{QStringLiteral("widgetController"), QVariant::fromValue(&m_widget)},
                                   {QStringLiteral("taskWorkspace"),QVariant::fromValue(&m_workspace)},{QStringLiteral("updateController"),QVariant::fromValue(m_updates.get())}});
    m_engine.loadFromModule(QStringLiteral("Daymark"), QStringLiteral("Main"));
    diagnostics::event("startup","qml.loaded",{{"root_available",!m_engine.rootObjects().isEmpty()},{"restricted_update",restricted}});
    if (m_engine.rootObjects().isEmpty()) {
        if (!smokeTest) {
            QMessageBox::critical(nullptr, QObject::tr("Daymark 启动失败"),
                                  QObject::tr("界面资源无法加载。请检查 Qt 运行库是否完整，并重新构建程序。"));
        }
        return false;
    }

    auto* widgetWindow = m_engine.rootObjects().first()->findChild<QQuickWindow*>(QStringLiteral("widgetWindow"));
    if(smokeTest && smokeProfile.isEmpty() && widgetWindow)
        for(const auto* name:{"widgetMenu","widgetTaskMenu"})
            if(auto* menu=widgetWindow->findChild<QObject*>(QString::fromLatin1(name)))
                QMetaObject::invokeMethod(menu,"useWindowFallbackForVerification");
    if(!restricted)m_widget.configureSettings(QDir(directory).filePath(QStringLiteral("ui.ini")));
    if (!restricted && !m_widget.attachWindow(widgetWindow)) {
        if (!smokeTest)
            QMessageBox::critical(nullptr, QObject::tr("Daymark 组件启动失败"), m_widget.errorText());
        return false;
    }

    auto* mainWindow=qobject_cast<QQuickWindow*>(m_engine.rootObjects().first());
    QObject::connect(mainWindow,&QQuickWindow::frameSwapped,&m_engine,[this,firstFrameClock]{if(m_telemetryStartupMS<0){m_telemetryStartupMS=firstFrameClock->elapsed();if(m_sync)m_sync->setTelemetryStartupMeasurement(m_telemetryStartupMS);}});
    QObject::connect(mainWindow,&QWindow::visibleChanged,&m_engine,[this](bool visible){if(visible && m_sync)m_sync->recordTelemetry(telemetry::Event::surfaceUsed(telemetry::Surface::Main));});
    auto lastSurface=std::make_shared<int>(-1);
    QObject::connect(&m_widget,&WidgetViewModel::stateChanged,&m_engine,[this,lastSurface]{const int form=m_widget.initialVisible()?m_widget.effectiveForm():-1;if(form!=*lastSurface){*lastSurface=form;if(m_sync && form>=0)m_sync->recordTelemetry(telemetry::Event::surfaceUsed(form==WidgetPresentation::Panel?telemetry::Surface::Widget:form==WidgetPresentation::Mini?telemetry::Surface::Mini:telemetry::Surface::Ball));}});
    QObject::connect(m_updates.get(),&UpdateController::updateReady,&m_engine,[this]{if(m_sync)m_sync->recordTelemetry(telemetry::Event::updateResult(telemetry::UpdateOutcome::Ready));});
    if(!restricted && !smokeTest && updateGate){
        auto recorded=std::make_shared<bool>(false);
        QObject::connect(mainWindow,&QQuickWindow::frameSwapped,&m_engine,[this,updateGate,recorded]{if(!*recorded && m_workspace.ready() && !m_workspace.busy())*recorded=updateGate->running();},Qt::QueuedConnection);
        QObject::connect(&m_workspace,&TaskWorkspace::stateChanged,mainWindow,&QQuickWindow::update);
    }
    QObject::connect(m_updates.get(),&UpdateController::restartRequested,&m_engine,[mainWindow]{QMetaObject::invokeMethod(mainWindow,"applicationCommand",Q_ARG(QVariant,QVariant(QStringLiteral("quitForUpdate"))));});
    QObject::connect(m_updates.get(),&UpdateController::updateReady,&m_engine,[this,mainWindow]{if(!mainWindow->isVisible()&&m_tray)m_tray->notify(QObject::tr("Daymark 更新已安装"),QObject::tr("重启后生效，可在关于页选择立即重启。"));});
    QObject::connect(&m_workspace,&TaskWorkspace::stateChanged,&m_engine,[this]{if(m_workspace.ready())m_updates->runtimeReady();});
    if(!smokeTest && !restricted)m_mainState=std::make_unique<WindowStateStore>(mainWindow,QDir(directory).filePath(QStringLiteral("ui.ini")));
    if(m_mainState)QObject::connect(m_mainState.get(),&WindowStateStore::saveFailed,&m_workspace,&TaskWorkspace::settingsFailed);
    // Native roots retain geometry and drafts; only hidden scene graphs are
    // disposable. The widget keeps its canvas throughout all visible forms.
    auto releaseHidden=[](QQuickWindow* surface){
        surface->setPersistentGraphics(false);
        surface->setPersistentSceneGraph(false);
        QObject::connect(surface,&QWindow::visibleChanged,surface,[surface](bool visible){
            if(!visible)QTimer::singleShot(0,surface,[surface]{if(!surface->isVisible())surface->releaseResources();});
        });
    };
    releaseHidden(mainWindow);
    for(auto* tool:mainWindow->findChildren<QQuickWindow*>())if(tool!=widgetWindow)releaseHidden(tool);
    QObject::connect(widgetWindow,&QWindow::visibleChanged,widgetWindow,[this,widgetWindow](bool visible){
        if(visible){widgetWindow->setPersistentGraphics(true);widgetWindow->setPersistentSceneGraph(true);}
        else QTimer::singleShot(0,widgetWindow,[this,widgetWindow]{
            // A native flag/layer change can briefly hide a logically visible
            // widget. Wait for the controller transaction before releasing.
            if(!widgetWindow->isVisible() && !m_widget.initialVisible()){
                widgetWindow->setPersistentGraphics(false);widgetWindow->setPersistentSceneGraph(false);widgetWindow->releaseResources();
            }
        });
    });
    auto* desktopCalendar=mainWindow->findChild<QWindow*>(QStringLiteral("desktopCalendarWindow"));
    if(!restricted){m_calendarState=std::make_unique<WindowStateStore>(desktopCalendar,QDir(directory).filePath(QStringLiteral("ui.ini")),nullptr,QStringLiteral("desktopCalendar"),desktopCalendar->minimumSize());
    QObject::connect(m_calendarState.get(),&WindowStateStore::saveFailed,&m_workspace,&TaskWorkspace::settingsFailed);}
    m_menus=std::make_unique<ApplicationMenus>([window=QPointer<QQuickWindow>(mainWindow)](const QString& action){
        auto* focused=QGuiApplication::focusWindow();
        const QStringList calendarActions={"new","day","week","month","year","calendarToday","calendarNext","calendarPrevious","calendarGoTo","calendarEdit"};
        if(focused && focused->objectName()==QStringLiteral("desktopCalendarWindow") && calendarActions.contains(action)){QMetaObject::invokeMethod(focused,"calendarCommand",Q_ARG(QVariant,QVariant(action)));return;}
        if(window)QMetaObject::invokeMethod(window,"applicationCommand",Q_ARG(QVariant,QVariant(action)));
    });
    if((!smokeTest || startupProbe) && !restricted)m_tray=std::make_unique<DesktopTray>(m_widget,mainWindow);
    QObject::connect(&m_workspace,&TaskWorkspace::reminderReady,&m_engine,[this](const QString& title,const QString& message){
        if(m_tray)m_tray->notify(title,message);
    });
    auto settingsWritable=std::make_shared<bool>(!restricted);
    QObject::connect(qApp,&QCoreApplication::aboutToQuit,&m_engine,[this,settingsWritable]{if(*settingsWritable)m_widget.saveSettings();});
    QObject::connect(&m_instance,&SingleInstance::activationRequested,&m_engine,[mainWindow]{
        if(mainWindow) {mainWindow->showNormal();mainWindow->requestActivate();}
    });
    auto startWorkspace=[this,directory,smokeProfile]{
        diagnostics::event("workspace","startup.requested");
        m_workspace.start(sync::ProfileIndex(directory).activePath());
        if(smokeProfile!=QStringLiteral("update-preflight")){
            m_syncCredentials=std::make_unique<SystemSyncCredentials>();
            m_sync=std::make_unique<sync::Coordinator>(m_workspace,directory,*m_syncCredentials);
            m_sync->setTelemetryMemorySampler([]{return telemetryPrivateCommittedBytes();});
            if(m_telemetryStartupMS>=0)m_sync->setTelemetryStartupMeasurement(m_telemetryStartupMS);
        }
    };
    if(!restricted)startWorkspace();
    else {
        mainWindow->contentItem()->setEnabled(false);
        auto firstFrame=std::make_shared<bool>(false);
        auto committed=std::make_shared<bool>(false);
        auto running=std::make_shared<bool>(false);
        QObject::connect(mainWindow,&QQuickWindow::frameSwapped,&m_engine,[this,firstFrame,committed,running,settingsWritable,updateGate,startWorkspace,directory,widgetWindow,mainWindow,desktopCalendar]{
            if(!*firstFrame){
                *firstFrame=true;
                if(!updateGate->commitReady()){QCoreApplication::exit(40);return;}
                *committed=true;*settingsWritable=true;m_chrome->setWritable(true);
                m_widget.configureSettings(QDir(directory).filePath(QStringLiteral("ui.ini")));
                if(!m_widget.attachWindow(widgetWindow)){QCoreApplication::exit(40);return;}
                m_mainState=std::make_unique<WindowStateStore>(mainWindow,QDir(directory).filePath(QStringLiteral("ui.ini")));
                m_calendarState=std::make_unique<WindowStateStore>(desktopCalendar,QDir(directory).filePath(QStringLiteral("ui.ini")),nullptr,QStringLiteral("desktopCalendar"),desktopCalendar->minimumSize());
                m_tray=std::make_unique<DesktopTray>(m_widget,mainWindow);
                startWorkspace();mainWindow->update();return;
            }
            if(*committed && !*running && m_workspace.ready() && !m_workspace.busy()){
                m_startup->refreshRegistration();
                *running=true;mainWindow->contentItem()->setEnabled(true);m_widget.setVisible(m_widget.initialVisible());
                if(!updateGate->running())qWarning()<<"Update running receipt unavailable";
            }
        },Qt::QueuedConnection);
        QObject::connect(&m_workspace,&TaskWorkspace::operationFinished,&m_engine,[mainWindow](const QString&,bool){mainWindow->update();});
    }
    if(autoStart){
        auto startupFinished=std::make_shared<bool>(false);
        QObject::connect(&m_workspace,&TaskWorkspace::stateChanged,mainWindow,[this,mainWindow,startupFinished]{
            if(*startupFinished)return;
            if(!m_workspace.busy() && !m_workspace.errorText().isEmpty())mainWindow->showNormal();
            if(m_workspace.ready() || (!m_workspace.busy() && !m_workspace.errorText().isEmpty()))*startupFinished=true;
        });
    }
    // Restore geometry and load appearance before exposing either window. The
    // QML root stays hidden while the composition root prepares its first scene.
    QTimer::singleShot(0,&m_engine,[this,mainWindow,smokeTest,restricted,preflight=smokeProfile==QStringLiteral("update-preflight"),activate=!smokeProfile.isEmpty()]{
        if(!restricted && !preflight && !m_widget.setVisible(m_widget.initialVisible())){
            if(!smokeTest)QMessageBox::critical(nullptr,QObject::tr("Daymark 组件启动失败"),m_widget.errorText());
            QCoreApplication::exit(1);return;
        }
        const bool hidden=m_startup->shouldHideMain(QCoreApplication::arguments().contains(QStringLiteral("--autostart")),restricted,m_widget.trayAvailable());
        mainWindow->setVisible(!preflight && !hidden);
        if(activate&&!preflight)activateSmokeWindow(mainWindow);
    });
    if(startupProbe){
        auto* timer=new QTimer(&m_engine);timer->setInterval(25);
        QObject::connect(timer,&QTimer::timeout,&m_engine,[this,mainWindow,timer]{
            if(!m_workspace.ready() || m_workspace.busy())return;
            timer->stop();const bool tray=m_widget.trayAvailable();
            if(mainWindow->isVisible()==tray){qCritical()<<"Silent startup visibility mismatch";QCoreApplication::exit(3);return;}
            if(tray){QMetaObject::invokeMethod(mainWindow,"showNormal");mainWindow->requestActivate();if(!mainWindow->isVisible()){QCoreApplication::exit(3);return;}}
            m_verificationCompleted=true;qInfo()<<"PASS: actual tray="<<tray<<" startup visibility and manual recovery";QCoreApplication::exit(m_qmlWarnings?3:0);
        });timer->start();QTimer::singleShot(15000,&m_engine,[]{QCoreApplication::exit(3);});return true;
    }
    m_systemEvents=std::make_unique<SystemEventFilter>([this]{m_workspace.refreshClock();m_widget.normalizeGeometry();if(m_mainState)m_mainState->normalize();});
    QObject::connect(qGuiApp,&QGuiApplication::applicationStateChanged,&m_workspace,[this](Qt::ApplicationState state){if(state==Qt::ApplicationActive)m_systemEvents->requestRefresh();});

    if(!smokeTest)return true;
    m_probes=std::make_unique<RuntimeProbes>(RuntimeProbes{
        m_engine,m_workspace,m_widget,m_chrome.get(),m_qmlWarnings,m_verificationCompleted,m_verificationPhase});
    return m_probes->start(mainWindow,widgetWindow,screenshotPath,soakSeconds,soakReport,smokeProfile);
}
} // namespace daymark
