#include "models/TaskWorkspace.h"
#include "../support/WorkspaceWait.h"
#include "persistence/SqliteDatabase.h"
#include "persistence/TaskRepository.h"
#include "services/TaskService.h"
#include <QAbstractItemModelTester>
#include <QTemporaryDir>
#include <QtTest>
#include <QSqlQuery>
#include <QElapsedTimer>
#include <QSettings>
#include <QDir>
#include <QTcpServer>
#include <QTcpSocket>
#include <QScopeGuard>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <memory>
#ifndef Q_MOC_RUN
#define DAYMARK_ACCOUNT_SYNC_EMBEDDED
#include "AccountSyncTest.cpp"
#endif

using namespace daymark;
class TaskWorkspaceTest : public QObject {
    Q_OBJECT
    static QVariantMap addWidgetCategory(TaskWorkspace& workspace,const QString& title,const QString& parent={}) {
        if(!workspace.saveCatalog({{"kind","project"},{"title",title},{"parentId",parent}}) || !daymark::test::awaitIdle(workspace))return {};
        for(const auto& value:workspace.widgetCategories())if(value.toMap().value("title")==title)return value.toMap();
        return {};
    }
private slots:
    void importPreviewCancellationAndProfileLifetime() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto json=directory.filePath("synthetic.json");
        {SqliteDatabase db;QVERIFY(db.open(directory.filePath("source.sqlite")).ok());TaskRepository repo(db.connection());SystemClock clock;TaskService service(repo,clock);QVERIFY(service.create("Synthetic import","inbox").ok());QVERIFY(DataTransfer(db).exportJson(json).ok());}
        TaskWorkspace workspace;workspace.start(directory.filePath("a.sqlite"));QVERIFY(daymark::test::awaitIdle(workspace));
        QVERIFY(workspace.previewImport(json));workspace.discardImport();QVERIFY(daymark::test::awaitIdle(workspace));
        QVERIFY(workspace.importSummary().isEmpty());QCOMPARE(workspace.tasks()->rowCount(),0);
        QSignalSpy operations(&workspace,&TaskWorkspace::operationFinished);
        QVERIFY(workspace.applyImport(false));QVERIFY(daymark::test::awaitIdle(workspace));
        QVERIFY(!operations.last().at(1).toBool());QCOMPARE(workspace.tasks()->rowCount(),0);
        QVERIFY(workspace.previewImport(json));QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(!workspace.importSummary().isEmpty());
        bool switched=false;workspace.switchSyncDatabase(directory.filePath("b.sqlite"),[&](Result<void> result){switched=result.ok();});QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(switched);QVERIFY(workspace.importSummary().isEmpty());
        QVERIFY(workspace.applyImport(false));QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(!operations.last().at(1).toBool());QCOMPARE(workspace.tasks()->rowCount(),0);
        QVERIFY(workspace.previewImport(json));QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(workspace.applyImport(false));QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(operations.last().at(1).toBool());QCOMPARE(workspace.tasks()->rowCount(),1);
        TaskWorkspace reload;reload.start(directory.filePath("a.sqlite"));QVERIFY(daymark::test::awaitIdle(reload));QCOMPARE(reload.tasks()->rowCount(),0);
    }

    void quickInputPreviewSettingsAndWidgetShareRules() {
        QTemporaryDir directory;TaskWorkspace workspace;workspace.start(directory.filePath("tasks.sqlite"));QVERIFY(daymark::test::awaitIdle(workspace));
        const auto title=QStringLiteral("明天15点联系客户");const auto preview=workspace.previewTaskInput(title);
        QCOMPARE(preview.value("state").toString(),QStringLiteral("ready"));QCOMPARE(preview.value("date").toString(),workspace.dateOffset(1));QVERIFY(preview.value("reminder").toBool());
        QVERIFY(workspace.createTask(title));QVERIFY(daymark::test::awaitIdle(workspace));workspace.setView("all");
        QString id;for(const auto& item:workspace.tasks()->items())if(item.title==title)id=item.id;
        QVERIFY(!id.isEmpty());QCOMPARE(workspace.task(id).value("startOn").toString(),workspace.dateOffset(1));QVERIFY(!workspace.task(id).value("remindAtUtc").toString().isEmpty());
        const auto category=addWidgetCategory(workspace,"Input category");QVERIFY(!category.isEmpty());
        QVERIFY(workspace.createWidgetTask(title,category.value("key").toString(),true,workspace.widgetProfileToken()));QVERIFY(daymark::test::awaitIdle(workspace));
        bool found=false;for(const auto& item:workspace.tasks()->items())if(item.title==title && (item.projectId==category.value("id").toString() || item.areaId==category.value("id").toString())){found=true;QCOMPARE(item.startOn.value(),QDate::fromString(workspace.dateOffset(1),Qt::ISODate));}QVERIFY(found);
        QVERIFY(!workspace.createTask("bad",false,{{"date",workspace.dateOffset(1)},{"time","25:00"},{"target","planned"},{"reminder",true}}));
        QVERIFY(workspace.createTask("忽略无效草稿时间",true,{{"untrusted",true}}));QVERIFY(daymark::test::awaitIdle(workspace));
        QVERIFY(workspace.setPreference("recognizeTaskTime",false));QCOMPARE(workspace.previewTaskInput(title).value("state").toString(),QStringLiteral("none"));
        QVERIFY(workspace.setPreference("recognitionReminderTime","08:30"));QVERIFY(!workspace.setPreference("recognitionReminderTime","99:00"));
        TaskWorkspace reload;reload.start(directory.filePath("tasks.sqlite"));QVERIFY(daymark::test::awaitIdle(reload));QVERIFY(!reload.preferences().value("recognizeTaskTime").toBool());QCOMPARE(reload.preferences().value("recognitionReminderTime").toString(),QStringLiteral("08:30"));
    }

    void hiddenCreationReportsCommittedIdentity() {
        QTemporaryDir directory;
        TaskWorkspace workspace;
        workspace.start(directory.filePath("tasks.sqlite"));
        QVERIFY(daymark::test::awaitIdle(workspace));
        workspace.setSearch(QStringLiteral("does-not-match"));
        QSignalSpy committed(&workspace,&TaskWorkspace::taskCreationCommitted);
        QVERIFY(workspace.createTask(QStringLiteral("Hidden task")));
        QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(committed.size(),1);
        const auto id=committed.first().at(0).toString();
        QCOMPARE(committed.first().at(1).toString(),QStringLiteral("create"));
        QVERIFY(!id.isEmpty());
        QCOMPARE(workspace.taskIndex(id),-1);
        QCOMPARE(workspace.task(id).value("title").toString(),QStringLiteral("Hidden task"));
        workspace.setSearch(QString());
        QTRY_VERIFY(workspace.taskIndex(id)>=0);
    }
    void stalledConnectionReportsModuleAndRequestWithoutRegistering()
    {
        QTemporaryDir directory;TaskWorkspace workspace;workspace.start(directory.filePath("timeout.sqlite"));
        QVERIFY(daymark::test::awaitIdle(workspace));daymark::test::sync_account::MemoryCredentials credentials;
        daymark::sync::Coordinator coordinator(workspace,directory.path(),credentials);QTRY_VERIFY(!workspace.syncState().isEmpty());
        QTcpServer server;QVERIFY(server.listen(QHostAddress::LocalHost));int requests=0;QByteArray request;
        connect(&server,&QTcpServer::newConnection,&server,[&]{auto* socket=server.nextPendingConnection();connect(socket,&QTcpSocket::disconnected,socket,&QObject::deleteLater);connect(socket,&QTcpSocket::readyRead,socket,[&,socket]{request+=socket->readAll();++requests;});});
        const auto previous=qgetenv("DAYMARK_SYNC_ALLOW_LOOPBACK_HTTP");qputenv("DAYMARK_SYNC_ALLOW_LOOPBACK_HTTP","1");
        const auto restore=qScopeGuard([&]{if(previous.isNull())qunsetenv("DAYMARK_SYNC_ALLOW_LOOPBACK_HTTP");else qputenv("DAYMARK_SYNC_ALLOW_LOOPBACK_HTTP",previous);});
        workspace.syncProbe(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()));
        QTRY_VERIFY_WITH_TIMEOUT(!workspace.syncState().value("busy").toBool(),20000);
        QCOMPARE(workspace.syncState().value("safe_error_code").toString(),QStringLiteral("syncNetworkTimeout"));
        QCOMPARE(workspace.syncState().value("diagnostic_code").toString(),QStringLiteral("S000-C103"));
        const auto diagnostic=workspace.syncState().value("diagnostic").toMap();
        QVERIFY(diagnostic.value("elapsed_ms").toLongLong()>=14000);QVERIFY(diagnostic.value("elapsed_ms").toLongLong()<20000);
        QCOMPARE(diagnostic.value("stage").toString(),QStringLiteral("waiting_response"));
        QVERIFY(diagnostic.value("qt_network_error").toInt()!=0);
        QVERIFY(!diagnostic.value("qt_network_error_name").toString().isEmpty());
        QVERIFY(!diagnostic.value("network_error_detail").toString().isEmpty());
        QCOMPARE(diagnostic.value("inactivity_timeout_ms").toInt(),15000);
        QVERIFY(!diagnostic.value("native_error_available").toBool());
        QVERIFY(request.startsWith("GET /v1/capabilities "));QVERIFY(!request.contains("/auth/register"));
        QVERIFY(!request.toLower().contains("authorization:"));QVERIFY(request.toLower().contains("x-daymark-request-id:"));
        QCOMPARE(requests,1);QVERIFY(credentials.values.isEmpty());
    }
    void authenticationDisconnectIsActionableAndPreservesLocalData()
    {
        QTemporaryDir directory;TaskWorkspace workspace;workspace.start(directory.filePath("disconnect.sqlite"));
        QVERIFY(diagnostics::start(directory.filePath("logs")));
        const auto stopLogs=qScopeGuard([]{diagnostics::stop();});
        QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(workspace.createTask("local-only"));QVERIFY(daymark::test::awaitIdle(workspace));
        const auto identity=workspace.tasks()->taskIdAt(0);const auto originalPath=workspace.databasePath();
        daymark::test::sync_account::MemoryCredentials credentials;
        sync::Coordinator coordinator(workspace,directory.path(),credentials);
        QTRY_VERIFY(workspace.syncState().contains("mode"));
        QTcpServer server;QVERIFY(server.listen(QHostAddress::LocalHost));
        int requests=0;
        connect(&server,&QTcpServer::newConnection,&server,[&]{
            auto* socket=server.nextPendingConnection();
            connect(socket,&QTcpSocket::disconnected,socket,&QObject::deleteLater);
            connect(socket,&QTcpSocket::readyRead,socket,[&,socket]{socket->readAll();++requests;socket->disconnectFromHost();});
        });
        const auto previous=qgetenv("DAYMARK_SYNC_ALLOW_LOOPBACK_HTTP");qputenv("DAYMARK_SYNC_ALLOW_LOOPBACK_HTTP","1");
        const auto restoreEnvironment=qScopeGuard([&]{if(previous.isNull())qunsetenv("DAYMARK_SYNC_ALLOW_LOOPBACK_HTTP");else qputenv("DAYMARK_SYNC_ALLOW_LOOPBACK_HTTP",previous);});
        const auto url=QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort());
        workspace.syncLogin(url,"synthetic-user","12345678");
        QTRY_VERIFY(!workspace.syncState().value("safe_error_code").toString().isEmpty());
        QCOMPARE(workspace.syncState().value("safe_error_code").toString(),QStringLiteral("syncNetworkConnectionClosed"));
        QCOMPARE(workspace.syncState().value("diagnostic_code").toString(),QStringLiteral("S000-C106"));
        const auto diagnostic=workspace.syncState().value("diagnostic").toMap();
        QCOMPARE(diagnostic.value("operation").toString(),QStringLiteral("capabilities"));
        QCOMPARE(diagnostic.value("qt_network_error").toInt(),int(QNetworkReply::RemoteHostClosedError));
        QCOMPARE(diagnostic.value("qt_network_error_name").toString(),QStringLiteral("RemoteHostClosedError"));
        QVERIFY(!diagnostic.value("request_id").toString().isEmpty());
        QVERIFY(diagnostic.value("elapsed_ms").toLongLong()>=0);
        QVERIFY(!QJsonDocument::fromVariant(diagnostic).toJson().contains("12345678"));
        QVERIFY(workspace.syncState().value("status").toString().contains(QStringLiteral("连接已中断")));
        QVERIFY(!workspace.syncState().value("busy").toBool());QVERIFY(!workspace.syncState().value("authenticated").toBool());
        QVERIFY(!workspace.syncState().value("status").toString().contains("12345678"));
        QCOMPARE(workspace.databasePath(),originalPath);QVERIFY(!workspace.task(identity).isEmpty());QVERIFY(credentials.values.isEmpty());
        QVERIFY(requests>=1); // Qt may retry an idempotent GET internally; no login POST succeeds.
        const auto previousRequests=requests;
        workspace.syncProbe(url);
        QTRY_VERIFY(!workspace.syncState().value("busy").toBool());
        QCOMPARE(workspace.syncState().value("diagnostic_code").toString(),QStringLiteral("S000-C106"));
        QVERIFY(requests>previousRequests);QCOMPARE(workspace.databasePath(),originalPath);
        QVERIFY(!workspace.task(identity).isEmpty());QVERIFY(credentials.values.isEmpty());
        diagnostics::stop();QByteArray logBytes;
        const auto logPath=directory.filePath("logs");
        for(const auto& name:QDir(logPath).entryList({"*.jsonl"},QDir::Files)){QFile log(QDir(logPath).filePath(name));QVERIFY(log.open(QIODevice::ReadOnly));logBytes+=log.readAll();}
        QVERIFY(logBytes.contains("request.finished"));QVERIFY(logBytes.contains("RemoteHostClosedError"));QVERIFY(logBytes.contains("S000-C106"));
        QVERIFY(!logBytes.contains("synthetic-user"));QVERIFY(!logBytes.contains("12345678"));QVERIFY(!logBytes.contains("local-only"));QVERIFY(!logBytes.contains(url.toUtf8()));
    }
    void widgetBrowseIsIndependentAndCreationKeepsOwnershipAtomic()
    {
        QTemporaryDir directory;TaskWorkspace workspace;workspace.start(directory.filePath("widget-context.sqlite"));QVERIFY(daymark::test::awaitIdle(workspace));
        const auto root=addWidgetCategory(workspace,"Work");QVERIFY(!root.isEmpty());
        const auto child=addWidgetCategory(workspace,"Delivery",root.value("id").toString());QVERIFY(!child.isEmpty());
        workspace.setView("all");workspace.setSearch("does not match");workspace.setTagFilter("missing");
        QVERIFY(workspace.setWidgetContext(root.value("key").toString()));const auto token=workspace.widgetProfileToken();
        QVERIFY(workspace.createWidgetTask("unscheduled",child.value("key").toString(),false,token));QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.widgetTasks()->rowCount(),1);QCOMPARE(workspace.todayTasks()->rowCount(),0);
        const auto first=workspace.widgetTasks()->taskIdAt(0);const auto saved=workspace.task(first);
        QCOMPARE(saved.value("projectId"),child.value("id"));QCOMPARE(saved.value("rowVersion").toLongLong(),1LL);QVERIFY(saved.value("startOn").toString().isEmpty());
        QVERIFY(workspace.createWidgetTask("today",child.value("key").toString(),true,token));QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.widgetTasks()->rowCount(),2);QCOMPARE(workspace.todayTasks()->rowCount(),1);
        QVERIFY(workspace.setWidgetCategoryToday(true));QCOMPARE(workspace.widgetTasks()->rowCount(),1);
        QCOMPARE(workspace.widgetTasks()->taskIdAt(0),workspace.todayTasks()->taskIdAt(0));
        QCOMPARE(workspace.view(),QString("all"));QTest::qWait(300);QCOMPARE(workspace.tasks()->rowCount(),0);
        QCOMPARE(workspace.widgetTasks()->rowCount(),1);QVERIFY(!workspace.createWidgetTask("wrong profile","today",true,"other-profile"));
        QVERIFY(!workspace.widgetBrowseError().isEmpty());QCOMPARE(workspace.todayTasks()->rowCount(),1);
        QVERIFY(workspace.setWidgetCategoryToday(false));QVERIFY(workspace.setWidgetContext("today"));QCOMPARE(workspace.widgetTasks()->items(),workspace.todayTasks()->items());
    }
    void widgetKeepsEachSubtaskUnderItsParent()
    {
        QTemporaryDir directory;
        TaskWorkspace workspace;
        workspace.start(directory.filePath("widget-hierarchy.sqlite"));
        QVERIFY(daymark::test::awaitIdle(workspace));
        const auto category=addWidgetCategory(workspace,"Work").value("key").toString();
        QVERIFY(workspace.setWidgetContext(category));
        const auto profile=workspace.widgetProfileToken();
        QVERIFY(workspace.createWidgetTask("Parent A",category,false,profile));
        QVERIFY(daymark::test::awaitIdle(workspace));
        const auto a=workspace.widgetTasks()->taskIdAt(0);
        QVERIFY(workspace.createWidgetTask("Parent B",category,false,profile));
        QVERIFY(daymark::test::awaitIdle(workspace));
        const auto b=workspace.widgetTasks()->taskIdAt(1-workspace.widgetTaskIndex(a));
        QVERIFY(workspace.createSubtask("Child B",b));
        QVERIFY(daymark::test::awaitIdle(workspace));
        QVERIFY(workspace.createSubtask(QStringLiteral("01、子任务"),a));
        QVERIFY(daymark::test::awaitIdle(workspace));
        auto verifyBranches=[&] {
            const auto& rows=workspace.widgetTasks()->items();
            QCOMPARE(rows.size(),4);
            for(const auto& parent:{a,b}){
                const auto row=workspace.widgetTaskIndex(parent);
                QVERIFY(row==0 || row==2);
                QCOMPARE(rows[row].listDepth,0);
                QCOMPARE(rows[row+1].listDepth,1);
                QCOMPARE(rows[row+1].parentTaskId,parent);
                QVERIFY(!workspace.canMoveWidgetTask(rows[row+1].id,1));
            }
            QCOMPARE(rows[workspace.widgetTaskIndex(a)+1].title,QStringLiteral("01、子任务"));
        };
        verifyBranches();
        const auto first=workspace.widgetTasks()->taskIdAt(0);
        QVERIFY(workspace.moveWidgetTask(first,1));
        QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.widgetTaskIndex(first),2);
        verifyBranches();
    }
    void widgetPreferencesRestoreAndStayInsideTheirProfile()
    {
        QTemporaryDir directory;const auto path=directory.filePath("first.sqlite");QString context,token;
        {
            TaskWorkspace workspace;workspace.start(path);QVERIFY(daymark::test::awaitIdle(workspace));
            const auto category=addWidgetCategory(workspace,"Private");QVERIFY(!category.isEmpty());context=category.value("key").toString();token=workspace.widgetProfileToken();
            const auto samePrefix=addWidgetCategory(workspace,"Print").value("key").toString();QVERIFY(!samePrefix.isEmpty());
            auto* rows=workspace.widgetCategoryRows();
            QVERIFY(rows->entry(rows->indexOf(context)).value("shortLabel")!=rows->entry(rows->indexOf(samePrefix)).value("shortLabel"));
            QVERIFY(workspace.setWidgetCategoryAlias(context,QStringLiteral("工作"),token));
            QVERIFY(!workspace.setWidgetCategoryAlias(context,"long",token));
            QSignalSpy resets(rows,&QAbstractItemModel::modelReset);
            for(const auto& value:workspace.widgetShortcuts())QVERIFY(workspace.setWidgetShortcut(value.toMap().value("key").toString(),false));
            QVERIFY(workspace.setWidgetContext(context));QVERIFY(workspace.setWidgetCategoryToday(true));QVERIFY(workspace.setWidgetShowShortcuts(false));
            QCOMPARE(resets.count(),0);
        }
        TaskWorkspace workspace;workspace.start(path);QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.widgetContext(),context);QVERIFY(workspace.widgetCategoryToday());QVERIFY(!workspace.widgetShowShortcuts());QVERIFY(workspace.widgetShortcuts().isEmpty());
        auto* rows=workspace.widgetCategoryRows();
        QCOMPARE(rows->entry(rows->indexOf(context)).value("shortLabel").toString(),QStringLiteral("工作"));
        bool finished=false,success=false;
        workspace.switchSyncDatabase(directory.filePath("second.sqlite"),[&](Result<void> result){success=result.ok();finished=true;});
        QTRY_VERIFY_WITH_TIMEOUT(finished,5000);QVERIFY(success);QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.widgetContext(),QString("today"));QVERIFY(!workspace.widgetCategoryToday());QVERIFY(workspace.widgetShowShortcuts());QVERIFY(workspace.widgetCategories().isEmpty());
        QCOMPARE(rows->rowCount(),0);
        QVERIFY(!workspace.setWidgetCategoryAlias(context,QStringLiteral("错误"),token));
        QVERIFY(!workspace.createWidgetTask("must not leak","today",true,token));QCOMPARE(workspace.widgetTasks()->rowCount(),0);
        finished=false;workspace.switchSyncDatabase(path,[&](Result<void> result){success=result.ok();finished=true;});
        QTRY_VERIFY_WITH_TIMEOUT(finished,5000);QVERIFY(success);QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.widgetContext(),context);QCOMPARE(workspace.widgetProfileToken(),token);QVERIFY(workspace.widgetShortcuts().isEmpty());
    }
    void widgetCategoriesShareCommittedSiblingOrder()
    {
        QTemporaryDir dir;
        TaskWorkspace workspace;
        workspace.start(dir.filePath("categories.sqlite"));
        QVERIFY(daymark::test::awaitIdle(workspace));
        const auto first=addWidgetCategory(workspace,"First");
        const auto child=addWidgetCategory(workspace,"Child",first.value("id").toString());
        const auto last=addWidgetCategory(workspace,"Last");
        QVERIFY(!child.isEmpty() && !last.isEmpty());
        QVariantMap actualLast;
        for(const auto& entry:workspace.widgetCategories()){
            const auto category=entry.toMap();
            if(category.value("depth").toInt()==0)actualLast=category;
        }
        const auto key=actualLast.value("key").toString();
        QVERIFY(!workspace.canMoveWidgetCategory(child.value("key").toString(),-1));
        QVERIFY(!workspace.canMoveWidgetCategory(child.value("key").toString(),1));
        QVERIFY(workspace.canMoveWidgetCategory(key,-1));
        QSignalSpy commits(&workspace,&TaskWorkspace::snapshotCommitted);
        QVERIFY(workspace.moveWidgetCategory(key,actualLast.value("rowVersion").toLongLong(),-1));
        QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.widgetCategories().first().toMap().value("id"),actualLast.value("id"));
        QCOMPARE(workspace.categoryTree().first().toMap().value("id"),actualLast.value("id"));
        QVERIFY(!commits.isEmpty());
        QVERIFY(!commits.first().first().toMap().value("changedCatalogIds").toStringList().isEmpty());
        QVERIFY(workspace.moveWidgetCategory(key,actualLast.value("rowVersion").toLongLong(),1));
        QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.categoryTree().first().toMap().value("id"),actualLast.value("id"));
        QVERIFY(!workspace.errorText().isEmpty());
    }
    void v1BindingCannotDropLocalCycleFacts()
    {
        QTemporaryDir dir;TaskWorkspace workspace;workspace.start(dir.filePath("cycle-bind.sqlite"));
        QVERIFY(daymark::test::awaitIdle(workspace));
        QVERIFY(workspace.createTodayTask("keep local cycle"));QVERIFY(daymark::test::awaitIdle(workspace));
        const auto id=workspace.todayTasks()->taskIdAt(0);
        const QVariantMap rule{{"active",true},{"frequency","DAILY"},{"rowVersion","0"},{"zone","UTC"}};
        QVERIFY(workspace.saveDetails(id,workspace.task(id).value("rowVersion").toLongLong(),{{"cycle",rule}}));
        QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.task(id).value("cycle").toMap().value("frequency").toString(),QStringLiteral("DAILY"));
        bool done=false;QString error;
        workspace.syncExecute(QStringLiteral("bind"),{},[&](const Result<QJsonObject>& result){error=result.error.key;done=true;});
        QTRY_VERIFY_WITH_TIMEOUT(done,5000);QCOMPARE(error,QStringLiteral("cycleSyncUnsupported"));
        QCOMPARE(workspace.task(id).value("cycle").toMap().value("frequency").toString(),QStringLiteral("DAILY"));
        workspace.setSyncState({{"mode",QStringLiteral("ACCOUNT")}});
        auto revised=rule;
        revised.insert("frequency",QStringLiteral("WEEKLY"));
        revised.insert("rowVersion",workspace.task(id).value("cycle").toMap().value("rowVersion"));
        QVERIFY(workspace.saveDetails(id,workspace.task(id).value("rowVersion").toLongLong(),{{"cycle",revised}}));
        QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.task(id).value("cycle").toMap().value("frequency").toString(),QStringLiteral("WEEKLY"));
    }
    void widgetArchiveFallbackAndLocalSortKeepOtherTasks()
    {
        QTemporaryDir directory;TaskWorkspace workspace;workspace.start(directory.filePath("widget-sort.sqlite"));QVERIFY(daymark::test::awaitIdle(workspace));
        auto category=addWidgetCategory(workspace,"Work");QVERIFY(!category.isEmpty());const auto context=category.value("key").toString();
        const auto other=addWidgetCategory(workspace,"Other");QVERIFY(!other.isEmpty());QVERIFY(workspace.setWidgetContext(context));
        const auto token=workspace.widgetProfileToken();QStringList outside;
        for(const auto& name:{QString("first"),QString("outside-a"),QString("outside-b"),QString("last")}){
            QVERIFY(workspace.createWidgetTask(name,name.startsWith("outside")?other.value("key").toString():context,true,token));QVERIFY(daymark::test::awaitIdle(workspace));
        }
        for(const auto& task:workspace.todayTasks()->items())if(task.title.startsWith("outside"))outside.append(task.id);
        QVERIFY(workspace.setWidgetCategoryToday(true));QCOMPARE(workspace.widgetTasks()->rowCount(),2);
        const auto last=workspace.widgetTasks()->taskIdAt(1);QVERIFY(workspace.moveWidgetTask(last,-1));QVERIFY(daymark::test::awaitIdle(workspace));QCOMPARE(workspace.widgetTasks()->taskIdAt(0),last);
        QStringList after;for(const auto& task:workspace.todayTasks()->items())if(task.title.startsWith("outside"))after.append(task.id);QCOMPARE(after,outside);
        QVERIFY(!workspace.canDropWidgetTask(last,outside.first()));
        for(const auto& value:workspace.categoryTree())if(value.toMap().value("id")==category.value("id"))category=value.toMap();
        category.insert("archived",true);QVERIFY(workspace.saveCatalog(category));QVERIFY(daymark::test::awaitIdle(workspace));
        QCOMPARE(workspace.widgetContext(),QString("today"));QVERIFY(!workspace.widgetBrowseError().isEmpty());
        const auto shortcuts=workspace.widgetShortcuts();QVERIFY(std::none_of(shortcuts.cbegin(),shortcuts.cend(),[&](const QVariant& value){return value.toMap().value("key")==context;}));
    }
    void widgetPreferenceWriteFailureKeepsBrowsingAndCanRetry()
    {
        QTemporaryDir directory;const auto path=directory.filePath("widget-write.sqlite");QVERIFY(QDir().mkdir(path+".widget.ini"));
        TaskWorkspace workspace;workspace.start(path);QVERIFY(daymark::test::awaitIdle(workspace));const auto category=addWidgetCategory(workspace,"Work");QVERIFY(!category.isEmpty());
        QVERIFY(workspace.setWidgetContext(category.value("key").toString()));QVERIFY(workspace.widgetPreferencesUnsaved());QVERIFY(!workspace.retryWidgetBrowsePreferences());
        QCOMPARE(workspace.widgetContext(),category.value("key").toString());QVERIFY(QDir().rmdir(path+".widget.ini"));
        QVERIFY(workspace.retryWidgetBrowsePreferences());QVERIFY(!workspace.widgetPreferencesUnsaved());
        QSettings saved(path+".widget.ini",QSettings::IniFormat);QCOMPARE(saved.value("context").toString(),workspace.widgetContext());
    }
    void navigationLeavesIndependentModelsStableUntilDataChanges()
    {
        QTemporaryDir directory;TaskWorkspace workspace;workspace.start(directory.filePath("navigation.sqlite"));QVERIFY(daymark::test::awaitIdle(workspace));
        QVERIFY(workspace.createTodayTask("independent"));QVERIFY(daymark::test::awaitIdle(workspace));const auto id=workspace.todayTasks()->taskIdAt(0);const auto initial=workspace.todayTasks()->items();const auto counts=workspace.viewCounts();
        QPersistentModelIndex selected(workspace.todayTasks()->index(0));QSignalSpy changed(workspace.todayTasks(),&QAbstractItemModel::dataChanged);
        workspace.setView("all");workspace.setView("someday");workspace.setTagFilter("absent");workspace.setProjectFilter("absent");workspace.setIncludeCompleted(true);workspace.setSearch("absent");QTest::qWait(300);
        QCOMPARE(workspace.todayTasks()->items(),initial);QCOMPARE(workspace.viewCounts(),counts);QCOMPARE(changed.count(),0);QCOMPARE(selected.data(TaskListModel::Id).toString(),id);
        const auto before=workspace.task(id);QVERIFY(workspace.saveTask(id,before.value("rowVersion").toLongLong(),"updated","",before.value("planningState").toString(),before.value("startOn").toString(),before.value("deadlineOn").toString(),true));QVERIFY(daymark::test::awaitIdle(workspace));QCOMPARE(workspace.todayTasks()->data(workspace.todayTasks()->index(0),TaskListModel::Title).toString(),QString("updated"));QVERIFY(changed.count()>0);
    }
    void indexedSnapshotRemainsCurrentAfterMutationsAndReload()
    {
        QTemporaryDir directory;TaskWorkspace workspace;workspace.start(directory.filePath("index.sqlite"));QVERIFY(daymark::test::awaitIdle(workspace));
        QVERIFY(workspace.createTodayTask("first"));QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(workspace.createTodayTask("second"));QVERIFY(daymark::test::awaitIdle(workspace));
        const auto first=workspace.todayTasks()->taskIdAt(0),second=workspace.todayTasks()->taskIdAt(1);QCOMPARE(workspace.task(first).value("title").toString(),QString("first"));
        const auto before=workspace.task(first);QVERIFY(workspace.saveTask(first,before.value("rowVersion").toLongLong(),"edited","",before.value("planningState").toString(),before.value("startOn").toString(),before.value("deadlineOn").toString(),before.value("todayFocus").toBool()));QVERIFY(daymark::test::awaitIdle(workspace));QCOMPARE(workspace.task(first).value("title").toString(),QString("edited"));
        QVERIFY(workspace.moveTodayTask(second,-1));QVERIFY(daymark::test::awaitIdle(workspace));QCOMPARE(workspace.todayTasks()->taskIdAt(0),second);QCOMPARE(workspace.task(first).value("title").toString(),QString("edited"));
        QVERIFY(workspace.changeState(second,workspace.task(second).value("rowVersion").toLongLong(),"delete"));QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(workspace.task(second).isEmpty());QVERIFY(workspace.task("absent").isEmpty());
        workspace.reload();QVERIFY(daymark::test::awaitIdle(workspace));QCOMPARE(workspace.task(first).value("title").toString(),QString("edited"));QVERIFY(workspace.task(second).isEmpty());
    }
    void listPermutationPreservesIdentityAndQuietRefresh()
    {
        TaskListModel model;QAbstractItemModelTester tester(&model,QAbstractItemModelTester::FailureReportingMode::QtTest);
        Task a;a.id="a";Task b;b.id="b";Task c;c.id="c";const QDate today(2026,11,4);
        model.replace({a,b,c},today);QPersistentModelIndex first(model.index(0)),last(model.index(2));
        QSignalSpy resets(&model,&QAbstractItemModel::modelReset),count(&model,&TaskListModel::countChanged),changed(&model,&QAbstractItemModel::dataChanged);
        model.replace({a,b,c},today);QCOMPARE(count.count(),0);QCOMPARE(changed.count(),0);
        b.title="edited";model.replace({c,b,a},today);QCOMPARE(first.row(),2);QCOMPARE(last.row(),0);QCOMPARE(first.data(TaskListModel::Id).toString(),QString("a"));QCOMPARE(model.data(model.index(1),TaskListModel::Title).toString(),QString("edited"));QCOMPARE(resets.count(),0);QCOMPARE(count.count(),0);
        model.replace({b,a},today);QVERIFY(!last.isValid());QCOMPARE(first.row(),1);QCOMPARE(count.count(),1);
        Task d;d.id="d";model.replace({d,b,a,c},today);QCOMPARE(first.row(),2);QCOMPARE(count.count(),2);
        model.replace({d,b,a,c},today.addDays(1));QVERIFY(changed.count()>0);QCOMPARE(resets.count(),0);
    }
    void listReplacementBaseline()
    {
        const QDate today(2026,11,4);const int requested=qEnvironmentVariableIntValue("DAYMARK_PERF_MODEL_SIZE"),size=requested>0?requested:10000;QList<Task> tasks;tasks.reserve(size);
        for(int i=0;i<size;++i){Task task;task.id=QString::number(i);task.title=QStringLiteral("synthetic");tasks.append(task);}
        TaskListModel model;model.replace(tasks,today);QSignalSpy count(&model,&TaskListModel::countChanged);
        QList<qint64> unchanged,reordered;
        for(int sample=0;sample<5;++sample){QElapsedTimer clock;clock.start();model.replace(tasks,today);unchanged.append(clock.nsecsElapsed());}
        auto reversed=tasks;std::reverse(reversed.begin(),reversed.end());
        for(int sample=0;sample<4;++sample){QElapsedTimer clock;clock.start();model.replace(sample%2?tasks:reversed,today);reordered.append(clock.nsecsElapsed());}
        std::sort(unchanged.begin(),unchanged.end());std::sort(reordered.begin(),reordered.end());
        qInfo()<<"PERF model tasks="<<tasks.size()<<"unchanged_median_us="<<unchanged[2]/1000.0<<"reverse_median_us="<<reordered[2]/1000.0<<"count_notifications="<<count.count();
        QCOMPARE(model.taskIdAt(0),tasks.first().id);QCOMPARE(model.rowCount(),size);
    }
    void widgetCommandsUseTodayWithoutChangingMainContext() {
        QTemporaryDir dir;const auto path=dir.filePath("widget-today.sqlite");TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));
        w.setView("all");w.setSearch("not matching widget tasks");w.setTagFilter("missing");
        for(int i=0;i<3;++i){QVERIFY(w.createTodayTask(QStringLiteral("widget %1").arg(i)));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());}
        QCOMPARE(w.view(),QStringLiteral("all"));QCOMPARE(w.tasks()->rowCount(),0);QCOMPARE(w.todayTasks()->rowCount(),3);
        const auto first=w.todayTasks()->taskIdAt(0),last=w.todayTasks()->taskIdAt(2);
        QVERIFY(!w.canDropTask(last,first));QVERIFY(w.canDropTodayTask(last,first));QVERIFY(w.dropTodayTask(last,first));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());QCOMPARE(w.todayTasks()->taskIdAt(0),last);
        QVERIFY(!w.canMoveTodayTask(last,-1));QVERIFY(w.moveTodayTask(last,1));QVERIFY(daymark::test::awaitIdle(w));
        const auto order=w.todayTasks()->selectionEntries(0,2);w.reload();QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.todayTasks()->selectionEntries(0,2),order);QCOMPARE(w.view(),QStringLiteral("all"));QCOMPARE(w.tasks()->rowCount(),0);
        QVERIFY(w.saveDetails(last,w.task(last).value("rowVersion").toLongLong(),{{"pinned",true}}));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.canDropTodayTask(last,first));
        const auto before=w.todayTasks()->selectionEntries(0,2);QVERIFY(!w.dropTodayTask(last,first));QCOMPARE(w.todayTasks()->selectionEntries(0,2),before);
        const auto second=w.todayTasks()->taskIdAt(2);
        {SqliteDatabase db;QVERIFY(db.open(path).ok());TaskRepository repo(db.connection());auto stale=repo.find(second).value;stale.notes="concurrent edit";QVERIFY(repo.update(stale,stale.rowVersion).ok());}
        QVERIFY(w.dropTodayTask(second,first));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());
        QCOMPARE(w.task(second).value("notes").toString(),QStringLiteral("concurrent edit"));QCOMPARE(w.todayTasks()->taskIdAt(2),second);
    }
    void reminderPopupDismissAndSnoozeSurviveRestartWithoutChangingTask() {
        QTemporaryDir dir;const auto path=dir.filePath("popup.sqlite");QString recurring,key;Task original;
        struct Clock: IClock {QDateTime now=QDateTime::currentDateTimeUtc().addSecs(-120);QDate localToday() const override{return now.toLocalTime().date();}QDateTime nowUtc() const override{return now;}} clock;
        {SqliteDatabase db;QVERIFY(db.open(path).ok());TaskRepository repo(db.connection());TaskService service(repo,clock);
            for(int i=0;i<2;++i){const auto task=service.create(QString::number(i),"today");QVERIFY(task.ok());TaskPatch patch;patch.remindAtUtc=FieldPatch<QString>::set(clock.now.addSecs(60+i).toString(Qt::ISODateWithMs));if(i==1)patch.reminderRepeat=FieldPatch<QString>::set("DAILY");const auto saved=service.edit(task.value.id,task.value.rowVersion,patch);QVERIFY(saved.ok());if(i==1)recurring=task.value.id;}}
        {TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.pendingReminderCount(),2);QCOMPARE(w.reminderAlerts().size(),2);
            const auto closed=w.reminderAlerts().first().toMap().value("key").toString();QVERIFY(w.acknowledgeReminder(closed));QCOMPARE(w.pendingReminderCount(),1);key=w.reminderAlerts().first().toMap().value("key").toString();QVERIFY(w.acknowledgeReminder(key,10));QCOMPARE(w.pendingReminderCount(),0);QVERIFY(!w.acknowledgeReminder(key,3));}
        {SqliteDatabase db;QVERIFY(db.open(path).ok());TaskRepository repo(db.connection());original=repo.find(recurring).value;QCOMPARE(original.reminderRepeat,QStringLiteral("DAILY"));QVERIFY(QDateTime::fromString(original.remindAtUtc,Qt::ISODateWithMs)>QDateTime::currentDateTimeUtc());}
        {TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.pendingReminderCount(),0);}
        {QSettings settings(path+".reminders.ini",QSettings::IniFormat);auto states=settings.value("presentation").toMap();auto saved=states.value(key).toMap();saved["until"]=QDateTime::currentDateTimeUtc().addSecs(-1).toString(Qt::ISODateWithMs);states[key]=saved;settings.setValue("presentation",states);settings.sync();QCOMPARE(settings.status(),QSettings::NoError);}
        {TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.pendingReminderCount(),1);QCOMPARE(w.reminderAlerts().first().toMap().value("taskId").toString(),recurring);QCOMPARE(w.task(recurring).value("remindAtUtc").toString(),original.remindAtUtc);
            QVERIFY(w.setPreference("reminderPopups",false));QCOMPARE(w.pendingReminderCount(),1);QVERIFY(w.setPreference("reminderPopups",true));QCOMPARE(w.pendingReminderCount(),1);
            QVERIFY(w.changeState(recurring,w.task(recurring).value("rowVersion").toLongLong(),"complete"));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.pendingReminderCount(),0);}
    }
    void activityConfirmationIsAtomicAndKeepsOriginalProfile() {
        QTemporaryDir dir;const auto path=dir.filePath("activity.sqlite");TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));w.setView("all");
        const auto profile=w.widgetProfileToken();
        auto preview=w.previewActivityInput(w.dateOffset(3)+QStringLiteral(" 14:00—15:30，在A会议室召开复盘会。")+w.dateOffset(2)+QStringLiteral("前提交材料。"));
        QVERIFY(preview.value("valid").toBool());auto candidates=preview.value("candidates").toList();QCOMPARE(candidates.size(),2);
        auto bad=candidates.last().toMap();bad["title"]=QString();candidates.last()=bad;
        QVERIFY(!w.createActivityTasks(candidates,"inbox",profile));QCOMPARE(w.tasks()->rowCount(),0);
        bad["title"]="reject batch";candidates.last()=bad;
        {SqliteDatabase db;QVERIFY(db.open(path).ok());QSqlQuery query(db.connection());QVERIFY(query.exec("CREATE TRIGGER reject_activity BEFORE INSERT ON tasks WHEN NEW.title='reject batch' BEGIN SELECT RAISE(ABORT,'injected failure'); END"));}
        QVERIFY(w.createActivityTasks(candidates,"inbox",profile));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QCOMPARE(w.tasks()->rowCount(),0);
        bad["title"]=QStringLiteral("提交材料");candidates.last()=bad;
        QVERIFY(w.createActivityTasks(candidates,"inbox",profile));QVERIFY(!w.createActivityTasks(candidates,"inbox",profile));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());QCOMPARE(w.tasks()->rowCount(),2);QCOMPARE(w.todayTasks()->rowCount(),0);
        bool scheduled=false,deadline=false;for(const auto& task:w.tasks()->items()){scheduled|=task.schedule.has_value();deadline|=task.deadlineOn.has_value();QVERIFY(task.remindAtUtc.isEmpty());QVERIFY(!task.notes.isEmpty());}QVERIFY(scheduled);QVERIFY(deadline);
        bool switched=false;w.switchSyncDatabase(dir.filePath("other.sqlite"),[&](Result<void> result){switched=result.ok();});QVERIFY(daymark::test::awaitIdle(w));QVERIFY(switched);
        QVERIFY(!w.createActivityTasks(candidates,"inbox",profile));QCOMPARE(w.tasks()->rowCount(),0);
    }
    void profileSwitchCancelsPendingHistoryAndRecoversAfterFailure(){
        QTemporaryDir dir;
        TaskWorkspace w;
        w.start(dir.filePath("first.sqlite"));
        QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.createTodayTask(QStringLiteral("source")));
        QVERIFY(daymark::test::awaitIdle(w));
        const auto id=w.todayTasks()->taskIdAt(0);
        w.setSyncApplyPaused(true);
        QString cancelled;
        w.syncExecute(QStringLiteral("batch"),{},[&](Result<QJsonObject> result){cancelled=result.error.key;});
        w.requestTaskEditHistory(id);
        QVERIFY(w.historyLoading());
        bool failed=false;
        w.switchSyncDatabase(dir.path(),[&](Result<void> result){failed=!result.ok();});
        QVERIFY(!w.historyLoading());
        QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(failed);
        w.setSyncApplyPaused(false);
        QTRY_COMPARE(cancelled,QStringLiteral("syncStaleCallback"));
        QCOMPARE(w.todayTasks()->taskIdAt(0),id);
        bool switched=false;
        w.switchSyncDatabase(dir.filePath("second.sqlite"),[&](Result<void> result){switched=result.ok();});
        QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(switched);
        QVERIFY(w.taskEditHistory().isEmpty());
        QVERIFY(w.taskCycleHistory().isEmpty());
        QCOMPARE(w.todayTasks()->rowCount(),0);
    }
    void accountOutboxFailureRollsBackTask(){
        QTemporaryDir directory;
        const auto path=directory.filePath("rollback.sqlite");
        SqliteDatabase database;
        QVERIFY(database.open(path).ok());
        QSqlQuery query(database.connection());
        QVERIFY(query.exec("INSERT INTO sync_profiles(profile_id,mode,server_origin,server_instance_id,user_id,dataset_id,data_epoch,generation,auth_state,installation_id,login_label,phase,initial_payload_json) "
                           "VALUES('p','ACCOUNT','https://example.invalid','s','u','d',1,1,'AUTHENTICATED','i','test','BOOTSTRAP','{}')"));
        QVERIFY(query.exec("CREATE TRIGGER deny_queue BEFORE INSERT ON sync_outbox BEGIN SELECT RAISE(ABORT,'reject'); END"));
        TaskWorkspace w;
        w.start(path);
        QVERIFY(daymark::test::awaitIdle(w));
        QSignalSpy commits(&w,&AccountPort::localMutationCommitted);
        QSignalSpy operations(&w,&TaskWorkspace::operationFinished);
        QVERIFY(w.createTodayTask("rolled back"));
        QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(!operations.isEmpty() && !operations.last()[1].toBool());
        QCOMPARE(commits.count(),0);
        QVERIFY(query.exec("SELECT count(*) FROM tasks") && query.next());
        QCOMPARE(query.value(0).toInt(),0);
        query.finish();
        QVERIFY(query.exec("DROP TRIGGER deny_queue"));
        QVERIFY(w.createTodayTask("committed"));
        QVERIFY(daymark::test::awaitIdle(w));
        QCOMPARE(commits.count(),1);
        QVERIFY(query.exec("SELECT count(*) FROM sync_outbox") && query.next());
        QCOMPARE(query.value(0).toInt(),1);
    }
    void historyFencesSameSelectionAndFailedPages(){
        TaskHistoryModel model;
        const auto old=model.select("task");
        const auto fresh=model.select("task");
        QVERIFY(!model.finish(old,{},{}));
        QVERIFY(model.loading());
        QVERIFY(model.finish(fresh,{{1},{}},{{2},{}}));
        const auto page=model.next();
        QCOMPARE(page.offset,1);
        QVERIFY(model.finish(page,{},Result<QVariantList>::failure(ErrorCode::PersistenceError,"read")));
        QCOMPARE(model.cycleRows(),QVariantList{2});
        const auto retry=model.next();
        QCOMPARE(retry.offset,1);
        model.reset();
        QVERIFY(!model.finish(retry,{},{{3},{}}));
        QVERIFY(!model.loading() && model.cycleRows().isEmpty());
    }
    void unchangedMaintenanceDoesNotPublishBrowse(){
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("quiet.sqlite"));QVERIFY(daymark::test::awaitIdle(w));
        QSignalSpy mutations(&w,&AccountPort::localMutationCommitted);
        QSignalSpy navigation(&w,&AccountPort::navigationChanged);
        QSignalSpy preferences(&w,&TaskWorkspace::preferencesChanged);
        QVERIFY(w.createTodayTask(QStringLiteral("maintenance regression")));
        QVERIFY(daymark::test::awaitIdle(w));
        QCOMPARE(w.todayTasks()->rowCount(),1);
        QSignalSpy browse(&w,&TaskWorkspace::widgetBrowseChanged),reset(w.widgetTasks(),&QAbstractItemModel::modelReset);
        QCOMPARE(mutations.count(),1);
        for(int i=0;i<5;++i){w.maintain();QVERIFY(daymark::test::awaitIdle(w));}
        QCOMPARE(browse.count(),0);QCOMPARE(reset.count(),0);
        QCOMPARE(mutations.count(),1);
        QCOMPARE(navigation.count(),0);
        QCOMPARE(preferences.count(),0);
        QSignalSpy finished(&w,&TaskWorkspace::operationFinished);
        for(int i=0;i<3;++i){finished.clear();w.refreshClock();QTRY_VERIFY(!finished.isEmpty());QVERIFY(daymark::test::awaitIdle(w));}
        QCOMPARE(browse.count(),0);QCOMPARE(reset.count(),0);
    }
    void widgetMoveUndoRejectsSubsequentChanges(){
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("move-conflict.sqlite"));QVERIFY(daymark::test::awaitIdle(w));
        const auto a=addWidgetCategory(w,"A"),b=addWidgetCategory(w,"B");
        const auto ak=a.value("key").toString(),bk=b.value("key").toString(),profile=w.widgetProfileToken();
        QVERIFY(w.setWidgetContext(ak));QVERIFY(w.createWidgetTask("parent",ak,false,profile));QVERIFY(daymark::test::awaitIdle(w));
        const auto id=w.widgetTasks()->taskIdAt(0);QVERIFY(w.createSubtask("child",id));QVERIFY(daymark::test::awaitIdle(w));
        const auto child=w.subtaskChoices(id).first().toMap().value("taskId").toString();
        QVERIFY(w.moveWidgetTaskToCategory(id,w.task(id).value("rowVersion").toLongLong(),bk,profile));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.saveDetails(child,w.task(child).value("rowVersion").toLongLong(),{{"notes","later change"}}));QVERIFY(daymark::test::awaitIdle(w));
        const auto parentBefore=w.task(id),childBefore=w.task(child);
        QVERIFY(w.undoWidgetMove());QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(!w.errorText().isEmpty());QCOMPARE(w.task(id),parentBefore);QCOMPARE(w.task(child),childBefore);
        QCOMPARE(w.task(child).value("projectId"),b.value("id"));
    }
    void completedWidgetAndMoveUndo(){
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("widget-extra.sqlite"));QVERIFY(daymark::test::awaitIdle(w));
        const auto a=addWidgetCategory(w,"A"),b=addWidgetCategory(w,"B");const auto ak=a.value("key").toString(),bk=b.value("key").toString(),profile=w.widgetProfileToken();
        QVERIFY(w.setWidgetContext(ak));QVERIFY(w.createWidgetTask("one",ak,false,profile));QVERIFY(daymark::test::awaitIdle(w));const auto id=w.widgetTasks()->taskIdAt(0);
        QVERIFY(w.createSubtask("child",id));QVERIFY(daymark::test::awaitIdle(w));const auto child=w.subtaskChoices(id).first().toMap().value("taskId").toString();
        QVERIFY(!w.moveWidgetTaskToCategory(child,w.task(child).value("rowVersion").toLongLong(),bk,profile));
        QVERIFY(w.moveWidgetTaskToCategory(id,w.task(id).value("rowVersion").toLongLong(),bk,profile));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.task(child).value("projectId"),b.value("id"));QVERIFY(w.canUndoWidgetMove());
        QVERIFY(w.undoWidgetMove());QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.task(id).value("projectId"),a.value("id"));QCOMPARE(w.task(child).value("projectId"),a.value("id"));QVERIFY(!w.canUndoWidgetMove());
        QVERIFY(w.moveWidgetTaskToCategory(child,w.task(child).value("rowVersion").toLongLong(),bk,profile,true));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.task(child).value("parentTaskId").toString(),QString());
        QVERIFY(w.undoWidgetMove());QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.task(child).value("parentTaskId").toString(),id);
        QVERIFY(w.changeState(id,w.task(id).value("rowVersion").toLongLong(),"complete"));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.widgetTasks()->rowCount(),0);
        QVERIFY(w.setPreference("widgetShowCompletedInCategory",true));QVERIFY(w.widgetCompletedCount()>0);QCOMPARE(w.widgetOpenCount(),0);
        w.setWidgetCompletedExpanded(false);QCOMPARE(w.widgetTasks()->rowCount(),0);QVERIFY(w.widgetCompletedCount()>0);w.setWidgetCompletedExpanded(true);QVERIFY(w.widgetTasks()->rowCount()>0);
        QVERIFY(w.setWidgetContext("today"));QCOMPARE(w.widgetCompletedCount(),0);
    }
    void widgetCategoryDropIsAtomicAndKeepsTaskProperties() {
        QTemporaryDir dir;const auto path=dir.filePath("widget-drop.sqlite");TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));
        const auto a=addWidgetCategory(w,"Source"),b=addWidgetCategory(w,"Target"),nested=addWidgetCategory(w,"Nested",b.value("id").toString());
        const auto source=a.value("key").toString(),target=nested.value("key").toString(),profile=w.widgetProfileToken();
        QVERIFY(w.createWidgetTask("parent",source,true,profile));QVERIFY(daymark::test::awaitIdle(w));const auto parent=w.widgetTasks()->taskIdAt(0);
        QVERIFY(!parent.isEmpty());QVERIFY(w.createSubtask("child",parent));QVERIFY(daymark::test::awaitIdle(w));const auto child=w.subtaskChoices(parent).first().toMap().value("taskId").toString();
        QVERIFY(w.saveDetails(parent,w.task(parent).value("rowVersion").toLongLong(),{{"important",true},{"pinned",true},{"remindAtUtc",QDateTime::currentDateTimeUtc().addDays(1).toString(Qt::ISODateWithMs)}}));QVERIFY(daymark::test::awaitIdle(w));
        const auto before=w.task(parent);const auto version=before.value("rowVersion").toLongLong();
        QVERIFY(!w.widgetCategoryDropReason(parent,version,source,profile).isEmpty());
        QVERIFY(!w.moveWidgetTaskToCategory(parent,version-1,target,profile));QCOMPARE(w.task(parent),before);
        QVERIFY(!w.moveWidgetTaskToCategory(parent,version,"project:missing",profile));QCOMPARE(w.task(parent),before);
        QVERIFY(!w.moveWidgetTaskToCategory(parent,version,target,"wrong-profile"));QCOMPARE(w.task(parent),before);
        {SqliteDatabase db;QVERIFY(db.open(path).ok());QSqlQuery query(db.connection());QVERIFY(query.exec("CREATE TRIGGER reject_child_move BEFORE UPDATE OF project_id ON tasks WHEN OLD.title='child' BEGIN SELECT RAISE(ABORT,'injected child move failure'); END"));}
        QVERIFY(w.moveWidgetTaskToCategory(parent,version,target,profile));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QCOMPARE(w.task(parent),before);QCOMPARE(w.task(child).value("projectId"),a.value("id"));
        {SqliteDatabase db;QVERIFY(db.open(path).ok());QSqlQuery query(db.connection());QVERIFY(query.exec("DROP TRIGGER reject_child_move"));}
        QVERIFY(w.moveWidgetTaskToCategory(parent,version,target,profile));QVERIFY(!w.moveWidgetTaskToCategory(parent,version,target,profile));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());
        const auto after=w.task(parent);QCOMPARE(after.value("projectId"),nested.value("id"));QCOMPARE(w.task(child).value("projectId"),nested.value("id"));QCOMPARE(w.task(child).value("parentTaskId").toString(),parent);
        for(const auto& field:{"startOn","deadlineOn","remindAtUtc","pinned","important","todayFocus"})QCOMPARE(after.value(field),before.value(field));
        QCOMPARE(w.widgetContext(),QString("today"));QVERIFY(w.setWidgetContext(target));
        QVERIFY(w.moveWidgetTaskToCategory(child,w.task(child).value("rowVersion").toLongLong(),source,profile,true));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.task(child).value("parentTaskId").toString().isEmpty());QCOMPARE(w.task(parent).value("projectId"),nested.value("id"));QCOMPARE(w.widgetContext(),target);
        bool switched=false;w.switchSyncDatabase(dir.filePath("other.sqlite"),[&](Result<void> result){switched=result.ok();});QVERIFY(daymark::test::awaitIdle(w));QVERIFY(switched);QVERIFY(!w.moveWidgetTaskToCategory(parent,version,target,profile));
    }
    void activityDateOnlyRangeSurvivesConfirmation() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("activity-range.sqlite"));QVERIFY(daymark::test::awaitIdle(w));w.setView("all");
        auto candidates=w.previewActivityInput(w.dateOffset(2)+QStringLiteral(" 外出调研")).value("candidates").toList();
        QCOMPARE(candidates.size(),1);auto candidate=candidates.first().toMap();candidate["endOn"]=w.dateOffset(4);candidates[0]=candidate;
        QVERIFY(w.createActivityTasks(candidates,"inbox",w.widgetProfileToken()));QVERIFY(daymark::test::awaitIdle(w));QVERIFY2(w.errorText().isEmpty(),qPrintable(w.errorText()));
        QCOMPARE(w.tasks()->rowCount(),1);const auto task=w.tasks()->items().first();QVERIFY(task.schedule);QVERIFY(task.schedule->allDay);
        QCOMPARE(task.schedule->startOn,QDate::fromString(w.dateOffset(2),Qt::ISODate));QCOMPARE(task.schedule->endOn,QDate::fromString(w.dateOffset(5),Qt::ISODate));
        QCOMPARE(w.todayTasks()->rowCount(),0);
    }
    void reminderInboxIncludesAllItemsAndUndoIsProfileScoped() {
        QTemporaryDir dir;const auto path=dir.filePath("inbox.sqlite");
        struct Clock:IClock {QDateTime now=QDateTime::currentDateTimeUtc().addSecs(-120);QDate localToday() const override{return now.toLocalTime().date();}QDateTime nowUtc() const override{return now;}} clock;
        {SqliteDatabase db;QVERIFY(db.open(path).ok());TaskRepository repo(db.connection());TaskService service(repo,clock);
            for(int i=0;i<12;++i){auto task=service.create(QString::number(i),"today");QVERIFY(task.ok());TaskPatch patch;patch.remindAtUtc=FieldPatch<QString>::set(clock.now.addSecs(30+i).toString(Qt::ISODateWithMs));QVERIFY(service.edit(task.value.id,task.value.rowVersion,patch).ok());}}
        TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.pendingReminderCount(),12);QCOMPARE(w.reminderAlerts().size(),12);
        QVERIFY(w.setPreference("reminderPopups",false));QCOMPARE(w.reminderAlerts().size(),12);
        const auto key=w.reminderAlerts().last().toMap().value("key").toString();
        QVERIFY(w.acknowledgeReminder(key,10));QCOMPARE(w.pendingReminderCount(),11);QVERIFY(w.canUndoReminder());
        QVERIFY(w.undoReminderAcknowledgement());QCOMPARE(w.pendingReminderCount(),12);QVERIFY(!w.canUndoReminder());
        QVERIFY(w.acknowledgeReminder(key));QCOMPARE(w.pendingReminderCount(),11);
        QVERIFY(w.undoReminderAcknowledgement());QCOMPARE(w.pendingReminderCount(),12);
        QVERIFY(w.acknowledgeReminder(key));
        bool switched=false;w.switchSyncDatabase(dir.filePath("other.sqlite"),[&](Result<void> result){switched=result.ok();});
        QVERIFY(daymark::test::awaitIdle(w));QVERIFY(switched);QVERIFY(!w.canUndoReminder());QVERIFY(!w.undoReminderAcknowledgement());
    }
    void reminderPresentationWriteFailureKeepsAlertAndProfileSwitchHidesIt() {
        QTemporaryDir dir;const auto path=dir.filePath("popup-failure.sqlite");
        struct Clock:IClock {QDateTime now=QDateTime::currentDateTimeUtc().addSecs(-120);QDate localToday() const override{return now.toLocalTime().date();}QDateTime nowUtc() const override{return now;}} clock;
        {SqliteDatabase db;QVERIFY(db.open(path).ok());TaskRepository repo(db.connection());TaskService service(repo,clock);const auto task=service.create("write failure","today");QVERIFY(task.ok());TaskPatch patch;patch.remindAtUtc=FieldPatch<QString>::set(clock.now.addSecs(60).toString(Qt::ISODateWithMs));QVERIFY(service.edit(task.value.id,task.value.rowVersion,patch).ok());}
        QVERIFY(QDir().mkdir(path+".reminders.ini"));
        TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.pendingReminderCount(),1);
        QVERIFY(!w.acknowledgeReminder(w.reminderAlerts().first().toMap().value("key").toString(),10));QCOMPARE(w.pendingReminderCount(),1);QVERIFY(!w.errorText().isEmpty());
        QVERIFY(!w.notifications().isEmpty());
        bool switched=false;w.switchSyncDatabase(dir.filePath("other.sqlite"),[&](Result<void> result){switched=result.ok();});
        QVERIFY(w.notifications().isEmpty());
        QCOMPARE(w.pendingReminderCount(),0);QVERIFY(daymark::test::awaitIdle(w));QVERIFY(switched);QCOMPARE(w.pendingReminderCount(),0);
    }
    void accountSyncRealServer() {
        if(qEnvironmentVariableIsEmpty("DAYMARK_SYNC_E2E_URL"))QSKIP("Run the Go TestQtDesktopEndToEnd harness with DAYMARK_QT_SYNC_TEST_EXE pointing to this target");
        QCOMPARE(daymark::test::sync_account::run(),0);
    }
    void repeatWeekdayUsesLocalCalendarAnchor() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("repeat-anchor.sqlite"));QVERIFY(daymark::test::awaitIdle(w));
        QCOMPARE(w.recurrenceWeekdayMask("2026-10-27"),2);
        QCOMPARE(w.recurrenceWeekdayMask("2026-11-01"),64);
        QCOMPARE(w.recurrenceWeekdayMask(""),1<<(QDate::fromString(w.dateOffset(0),Qt::ISODate).dayOfWeek()-1));
    }
    void inlineListDraftIsReadOnlyAndCreationIsAtomic() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("inline-draft.sqlite"));QVERIFY(daymark::test::awaitIdle(w));
        w.setView("today");const auto today=w.listDraft();QCOMPARE(today.value("startOn").toString(),w.dateOffset(0));QCOMPARE(w.tasks()->rowCount(),0);
        QVERIFY(w.saveCatalog({{"kind","project"},{"title","draft category"}}));QVERIFY(daymark::test::awaitIdle(w));const auto id=w.categoryTree().first().toMap().value("id").toString();
        w.setView("project:"+id);const auto draft=w.listDraft();QCOMPARE(draft.value("projectId").toString(),id);QCOMPARE(w.tasks()->rowCount(),0);
        QVERIFY(w.createInlineTask("invalid draft","notes","ACTIVE","","",false,{{"projectId",id},{"schedule",QVariantMap{{"allDay",true},{"startDate","2026-10-22"},{"endDate","2026-10-20"}}}}));
        QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QCOMPARE(w.tasks()->rowCount(),0);
        QVERIFY(w.createInlineTask("new inline task","all fields together",draft.value("planningState").toString(),draft.value("startOn").toString(),draft.value("deadlineOn").toString(),false,{{"projectId",id},{"important",true}}));
        QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());QCOMPARE(w.tasks()->rowCount(),1);
        const auto task=w.tasks()->items().first();QCOMPARE(task.title,"new inline task");QCOMPARE(task.notes,"all fields together");QCOMPARE(task.projectId,id);QVERIFY(task.important);
    }
    void batchFlagsAndDeleteUndoPreserveUnselectedTasks() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("batch-actions.sqlite"));QVERIFY(daymark::test::awaitIdle(w,true));w.setView("all");
        auto idFor=[&](const QString& title){for(const auto& task:w.tasks()->items())if(task.title==title)return task.id;return QString();};
        QVERIFY(w.createTask("batch parent"));QVERIFY(daymark::test::awaitIdle(w));const auto parent=idFor("batch parent");
        QVERIFY(w.createSubtask("live child",parent));QVERIFY(daymark::test::awaitIdle(w));const auto child=idFor("live child");
        QVERIFY(w.createSubtask("old deleted child",parent));QVERIFY(daymark::test::awaitIdle(w));const auto prior=idFor("old deleted child");
        QVERIFY(w.createTask("independent"));QVERIFY(daymark::test::awaitIdle(w));const auto other=idFor("independent");
        QVERIFY(!parent.isEmpty() && !child.isEmpty() && !prior.isEmpty() && !other.isEmpty());
        QVERIFY(w.changeState(prior,w.task(prior).value("rowVersion").toLongLong(),"delete"));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.batchTasks({w.task(parent),w.task(other)},"important","1"));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.task(parent).value("important").toBool() && w.task(other).value("important").toBool());QVERIFY(!w.task(child).value("important").toBool());
        const QVariantList selection{w.task(parent),w.task(child),w.task(other)};QCOMPARE(w.batchImpact(selection,"delete"),3);
        QVERIFY(w.batchTasks(selection,"delete",{}));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());QVERIFY(w.canUndo());QCOMPARE(w.tasks()->rowCount(),0);
        QVERIFY(w.undoDelete());QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());QVERIFY(!w.canUndo());QCOMPARE(w.tasks()->rowCount(),3);
        w.setView("trash");QCOMPARE(w.tasks()->rowCount(),1);QCOMPARE(w.tasks()->items().first().id,prior);
        w.setView("all");
        QVERIFY(w.batchTasks({w.task(parent),w.task(other)},"delete",{}));QVERIFY(daymark::test::awaitIdle(w));
        SqliteDatabase external;QVERIFY(external.open(dir.filePath("batch-actions.sqlite")).ok());QSqlQuery changed(external.connection());
        changed.prepare("UPDATE tasks SET row_version=row_version+1 WHERE id=?");changed.addBindValue(parent);QVERIFY(changed.exec());
        QVERIFY(w.undoDelete());QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QVERIFY(w.canUndo());
        w.setView("trash");QCOMPARE(w.tasks()->rowCount(),4);
        qint64 deletedVersion=0;for(const auto& task:w.tasks()->items())if(task.id==other)deletedVersion=task.rowVersion;
        QVERIFY(deletedVersion>0);QVERIFY(w.changeState(other,deletedVersion,"restore"));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.errorText().isEmpty());QVERIFY(!w.canUndo());QCOMPARE(w.tasks()->rowCount(),3);
        QVariantList restoreParent;
        for(const auto& entry:w.tasks()->selectionEntries(0,w.tasks()->rowCount()-1))if(entry.toMap().value("taskId")==parent)restoreParent.append(entry);
        QCOMPARE(restoreParent.size(),1);QVERIFY(w.task(parent).isEmpty());QCOMPARE(w.batchImpact(restoreParent,"restore"),2);
        QVERIFY(w.batchTasks(restoreParent,"restore",{}));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.errorText().isEmpty());QCOMPARE(w.tasks()->rowCount(),1);QCOMPARE(w.tasks()->items().first().id,prior);
        w.setView("all");QCOMPARE(w.tasks()->rowCount(),3);QCOMPARE(w.task(child).value("parentTaskId").toString(),parent);
    }
    void calendarKeepsScopeAndIgnoresTreeVisibility() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("calendar-scope.sqlite"));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.saveCatalog({{"kind","project"},{"title","A"}}));QVERIFY(daymark::test::awaitIdle(w));const auto category=w.categoryTree().first().toMap();
        w.setView("project:"+category.value("id").toString());QVERIFY(w.createTask("owned"));QVERIFY(daymark::test::awaitIdle(w));const auto owned=w.tasks()->items().first();
        QVERIFY(w.saveTask(owned.id,owned.rowVersion,owned.title,"","ACTIVE",w.dateOffset(0),"",false));QVERIFY(daymark::test::awaitIdle(w));
        w.setView("inbox");QVERIFY(w.createTask("unclassified"));QVERIFY(daymark::test::awaitIdle(w));const auto other=w.tasks()->items().first();
        QVERIFY(w.saveTask(other.id,other.rowVersion,other.title,"","ACTIVE",w.dateOffset(0),"",false));QVERIFY(daymark::test::awaitIdle(w));
        w.setView("project:"+category.value("id").toString());w.setView("month");QCOMPARE(w.scope(),"project:"+category.value("id").toString());
        QSet<QString> ids;for(const auto& value:w.calendarDays())for(const auto& entry:value.toMap().value("entries").toList())ids.insert(entry.toMap().value("taskId").toString());QCOMPARE(ids,QSet<QString>{owned.id});
        w.setScope("inbox");QCOMPARE(w.view(),QString("month"));QCOMPARE(w.scope(),QString("inbox"));
        ids.clear();for(const auto& value:w.calendarDays())for(const auto& entry:value.toMap().value("entries").toList())ids.insert(entry.toMap().value("taskId").toString());QCOMPARE(ids,QSet<QString>{other.id});
        w.setScope("trash");QCOMPARE(w.view(),QString("trash"));
    }
    void ordinaryListsPersistManualOrderAcrossDateDifferences(){
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("ordinary-order.sqlite"));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.createTask("dated"));QVERIFY(daymark::test::awaitIdle(w));const auto first=w.tasks()->items().first().id;
        QVERIFY(w.createTask("undated"));QVERIFY(daymark::test::awaitIdle(w));QString second;for(const auto& task:w.tasks()->items())if(task.title=="undated")second=task.id;QVERIFY(!second.isEmpty());QVERIFY(w.saveTask(first,1,"dated","","ACTIVE",w.dateOffset(2),w.dateOffset(3),false));QVERIFY(daymark::test::awaitIdle(w));
        for(const auto& view:{QStringLiteral("inbox"),QStringLiteral("all")}){w.setView(view);QVERIFY(w.taskReorderingAllowed());const auto from=w.tasks()->items().first().id,to=w.tasks()->items().last().id;QVERIFY(w.dropTask(from,to));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.taskIndex(from),1);w.reload();QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.taskIndex(from),1);}
        w.setView("scheduled");QVERIFY(!w.taskReorderingAllowed());QVERIFY(!w.dropTask(first,second));w.setView("inbox");w.setSearch("dated");QVERIFY(!w.taskReorderingAllowed());QVERIFY(!w.dropTask(first,second));w.setSearch("");
        QVERIFY(w.saveDetails(first,w.task(first).value("rowVersion").toLongLong(),{{"pinned",true}}));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.dropTask(first,second));QVERIFY(!w.canMoveTask(first,1));
    }
    void legacyHiddenCategoryUsesArchiveWithoutLosingMetadata() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("category-archive.sqlite")));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("project")},{"title",QStringLiteral("legacy")},{"status",QStringLiteral("COMPLETED")},{"planningState",QStringLiteral("SOMEDAY")},{"startOn",QStringLiteral("2026-10-01")},{"description",QStringLiteral("keep")}}));QVERIFY(daymark::test::awaitIdle(w));
        auto item=w.categoryTree().first().toMap();QVERIFY(item.value("archived").toBool());QVERIFY(item.value("hidden").toBool());QVERIFY(w.navigationCatalog().isEmpty());
        item.insert("archived",false);item.insert("status",QStringLiteral("OPEN"));item.insert("planningState",QStringLiteral("ACTIVE"));QVERIFY(w.saveCatalog(item));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());
        QCOMPARE(w.navigationCatalog().size(),1);const auto restored=w.categoryTree().first().toMap();QCOMPARE(restored.value("id"),item.value("id"));QCOMPARE(restored.value("startOn"),item.value("startOn"));QCOMPARE(restored.value("description"),item.value("description"));QVERIFY(!restored.value("archived").toBool());
    }
    void categoryTreeMovePreservesMetadataAndTaskOwnership() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("tree-move.sqlite")));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("project")},{"title",QStringLiteral("Work")},{"description",QStringLiteral("keep me")},{"startOn",QStringLiteral("2026-10-01")}}));QVERIFY(daymark::test::awaitIdle(w));const auto root=w.categoryTree().first().toMap();
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("project")},{"title",QStringLiteral("Release")},{"parentId",root.value("id")}}));QVERIFY(daymark::test::awaitIdle(w));auto child=w.categoryTree().last().toMap();
        QCOMPARE(child.value("path").toString(),QStringLiteral("Work / Release"));QCOMPARE(child.value("parentTitle"),root.value("title"));QCOMPARE(w.categoryTree().first().toMap().value("childCount").toInt(),1);
        w.setView(QStringLiteral("project:")+child.value("id").toString());QVERIFY(w.createTask(QStringLiteral("owned")));QVERIFY(daymark::test::awaitIdle(w));const auto task=w.tasks()->items().first();
        QVERIFY(w.reparentCategory(root.value("id").toString(),root.value("rowVersion").toLongLong(),child.value("id").toString()));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QCOMPARE(w.task(task.id).value("projectId"),child.value("id"));
        QVERIFY(w.reparentCategory(child.value("id").toString(),child.value("rowVersion").toLongLong(),QString()));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());
        for(const auto& value:w.categoryTree())if(value.toMap().value("id")==child.value("id"))child=value.toMap();QCOMPARE(child.value("depth").toInt(),0);QCOMPARE(child.value("path"),child.value("title"));
        QVERIFY(w.reparentCategory(root.value("id").toString(),root.value("rowVersion").toLongLong(),child.value("id").toString()));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());
        const auto moved=w.categoryTree().last().toMap();QCOMPARE(moved.value("id"),root.value("id"));QCOMPARE(moved.value("description"),root.value("description"));QCOMPARE(moved.value("startOn"),root.value("startOn"));
        QVERIFY(w.reparentCategory(root.value("id").toString(),root.value("rowVersion").toLongLong(),QString()));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QCOMPARE(w.categoryTree().last().toMap(),moved);
        auto archived=child;archived.insert("archived",true);QVERIFY(w.saveCatalog(archived));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.navigationCatalog().isEmpty());QCOMPARE(w.categoryTree().size(),2);
        QCOMPARE(w.task(task.id).value("projectId"),child.value("id"));
    }
    void smartViewChildrenStayIndependentOfOrdinaryTreePreference() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("child-tree.sqlite")));QVERIFY(daymark::test::awaitIdle(w));w.setView("today");QVERIFY(w.createTask("parent"));QVERIFY(daymark::test::awaitIdle(w));const auto parent=w.tasks()->items().first();QVERIFY(w.createSubtask("child",parent.id));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.tasks()->rowCount(),1);QCOMPARE(w.tasks()->items().first().pendingSubtasks,1);const auto child=w.subtaskChoices(parent.id).first().toMap();
        w.setView("all");QCOMPARE(w.tasks()->rowCount(),2);QCOMPARE(w.tasks()->items()[1].listDepth,1);w.setTaskChildrenExpanded(parent.id,false);QCOMPARE(w.tasks()->rowCount(),1);w.setTaskChildrenExpanded(parent.id,true);w.setPreference("listShowSubtasks",false);QCOMPARE(w.tasks()->rowCount(),1);
        QVERIFY(w.saveTask(child.value("taskId").toString(),child.value("rowVersion").toLongLong(),"child",QString(),"ACTIVE",QDate::currentDate().toString(Qt::ISODate),QString(),false));QVERIFY(daymark::test::awaitIdle(w));w.setView("today");QCOMPARE(w.tasks()->rowCount(),2);QCOMPARE(w.tasks()->items()[1].listDepth,0);w.setTaskChildrenExpanded(parent.id,false);QCOMPARE(w.tasks()->rowCount(),2);QCOMPARE(w.viewCounts().value("today").toInt(),2);w.setView("scheduled");QCOMPARE(w.tasks()->rowCount(),2);
        QVERIFY(w.changeState(parent.id,w.task(parent.id).value("rowVersion").toLongLong(),"delete"));QVERIFY(daymark::test::awaitIdle(w));w.setView("trash");QCOMPARE(w.tasks()->rowCount(),2);QCOMPARE(w.tasks()->items().first().id,parent.id);QCOMPARE(w.tasks()->items()[1].listDepth,1);QCOMPARE(w.viewCounts().value("trash").toInt(),2);QVERIFY(w.undoDelete());QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.tasks()->rowCount(),0);w.setView("all");w.setTaskChildrenExpanded(parent.id,true);w.setPreference("listShowSubtasks",true);QCOMPARE(w.tasks()->rowCount(),2);
    }
    void parentPickerOnlyOffersLegalRoots() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath("parent-options.sqlite"));QVERIFY(daymark::test::awaitIdle(w));w.setView("all");QVERIFY(w.createTask("root"));QVERIFY(daymark::test::awaitIdle(w));const auto root=w.tasks()->items().first();
        QVERIFY(w.createSubtask("child",root.id));QVERIFY(daymark::test::awaitIdle(w));const auto child=w.subtaskChoices(root.id).first().toMap();
        QVERIFY(w.parentTaskChoices(root.id,QString()).isEmpty());const auto choices=w.parentTaskChoices(child.value("taskId").toString(),QString());QCOMPARE(choices.size(),1);QCOMPARE(choices.first().toMap().value("id").toString(),root.id);
        const auto before=w.tasks()->rowCount();QVERIFY(w.createSubtask("forbidden",child.value("taskId").toString()));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QCOMPARE(w.tasks()->rowCount(),before);QVERIFY(w.subtaskChoices(child.value("taskId").toString()).isEmpty());
    }
    void categoriesProjectTwoLevelsAndPromoteWithoutMovingTasks() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("categories.sqlite")));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("project")},{"title",QStringLiteral("Work")}}));QVERIFY(daymark::test::awaitIdle(w));const auto root=w.catalogOf(QStringLiteral("project")).first().toMap();
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("project")},{"title",QStringLiteral("Release")},{"parentId",root.value("id")}}));QVERIFY(daymark::test::awaitIdle(w));
        auto nav=w.navigationCatalog();QCOMPARE(nav.size(),2);QCOMPARE(nav[0].toMap().value("title").toString(),QStringLiteral("Work"));QCOMPARE(nav[1].toMap().value("depth").toInt(),1);
        const auto child=nav[1].toMap();w.setView(QStringLiteral("project:")+child.value("id").toString());QVERIFY(w.createTask(QStringLiteral("same task")));QVERIFY(daymark::test::awaitIdle(w));const auto id=w.tasks()->items().first().id;
        w.setView(QStringLiteral("project:")+root.value("id").toString());QCOMPARE(w.tasks()->rowCount(),1);
        auto promoted=child;promoted.insert(QStringLiteral("parentId"),QString());QVERIFY(w.saveCatalog(promoted));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.tasks()->rowCount(),0);QCOMPARE(w.task(id).value("projectId"),child.value("id"));
        for(const auto& value:w.navigationCatalog())QCOMPARE(value.toMap().value("depth").toInt(),0);
    }
    void taskAndEventRangesShareOverflowWithoutLosingAgendaEntries() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("mixed-ranges.sqlite")));QVERIFY(daymark::test::awaitIdle(w));
        for(int i=0;i<4;++i){QVERIFY(w.createTask(QStringLiteral("task range %1").arg(i)));QVERIFY(daymark::test::awaitIdle(w));QString id;for(const auto& task:w.tasks()->items())if(task.title==QStringLiteral("task range %1").arg(i))id=task.id;QVERIFY(!id.isEmpty());
            QVERIFY(w.saveTask(id,1,QStringLiteral("task range %1").arg(i),QString(),QStringLiteral("ACTIVE"),QStringLiteral("2024-02-28"),QStringLiteral("2024-03-03"),false));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());}
        QVERIFY(w.saveEvent({{"title",QStringLiteral("event range")},{"startDate",QStringLiteral("2024-02-28")},{"endDate",QStringLiteral("2024-03-03")}}));QVERIFY(daymark::test::awaitIdle(w));
        bool checked=false;
        for(const auto& value:w.calendarDaysFor(QStringLiteral("2024-02-29"),false)){
            const auto day=value.toMap();if(day.value("date")!=QStringLiteral("2024-02-29"))continue;checked=true;
            QCOMPARE(day.value("entries").toList().size(),4);QCOMPARE(day.value("events").toList().size(),1);
            QCOMPARE(day.value("hiddenTaskBands").toInt()+day.value("hiddenEventBands").toInt(),2);QCOMPARE(day.value("bandLanes").toInt(),3);
        }
        QVERIFY(checked);
    }
    void taskRangesSplitAcrossWeeksAndRemainOneTask() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("task-range.sqlite")));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.createTask(QStringLiteral("span")));QVERIFY(daymark::test::awaitIdle(w));
        const auto id=w.tasks()->data(w.tasks()->index(0),TaskListModel::Id).toString();QVERIFY(w.saveTask(id,1,QStringLiteral("span"),QString(),QStringLiteral("ACTIVE"),QStringLiteral("2026-10-24"),QStringLiteral("2026-11-20"),false));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());
        const auto task=w.task(id);QVariantList segments;int interior=0;
        for(const auto& value:w.calendarDaysFor(QStringLiteral("2026-10-24"),false)){
            const auto day=value.toMap();for(const auto& band:day.value("bands").toList())if(band.toMap().value("taskId")==id)segments.append(band);
            if(day.value("date")==QStringLiteral("2026-11-01")){const auto entries=day.value("entries").toList();QCOMPARE(entries.size(),1);QCOMPARE(entries.first().toMap().value("kind").toString(),QStringLiteral("range"));++interior;}
        }
        QCOMPARE(interior,1);QCOMPARE(segments.size(),3);QCOMPARE(segments.first().toMap().value("column").toInt(),5);QCOMPARE(segments.first().toMap().value("span").toInt(),2);
        QVERIFY(segments.first().toMap().value("startsHere").toBool());QVERIFY(!segments.last().toMap().value("endsHere").toBool());
        segments.clear();for(const auto& value:w.calendarDaysFor(QStringLiteral("2026-11-01"),false))for(const auto& band:value.toMap().value("bands").toList())if(band.toMap().value("taskId")==id)segments.append(band);
        QCOMPARE(segments.size(),4);QVERIFY(!segments.first().toMap().value("startsHere").toBool());QVERIFY(segments.last().toMap().value("endsHere").toBool());
        QCOMPARE(w.task(id),task);
        QVERIFY(w.saveTask(id,task.value("rowVersion").toLongLong(),QStringLiteral("span"),QString(),QStringLiteral("SOMEDAY"),QStringLiteral("2026-10-24"),QStringLiteral("2026-11-20"),false));QVERIFY(daymark::test::awaitIdle(w));
        for(const auto& day:w.calendarDaysFor(QStringLiteral("2026-11-01"),false))QVERIFY(day.toMap().value("bands").toList().isEmpty());
    }
    void searchNotifiesQmlReorderingPermissionBeforeDebounce() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("search-binding.sqlite")));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());
        w.setView(QStringLiteral("today"));QVERIFY(w.createTask(QStringLiteral("needle")));QVERIFY(daymark::test::awaitIdle(w));
        QQmlEngine engine;engine.rootContext()->setContextProperty(QStringLiteral("controller"),&w);
        QQmlComponent component(&engine);component.setData("import QtQml\nQtObject { property bool canSort: controller.taskReorderingAllowed }",QUrl());
        std::unique_ptr<QObject> binding(component.create());QVERIFY2(binding,qPrintable(component.errorString()));QVERIFY(binding->property("canSort").toBool());
        const auto count=w.tasks()->rowCount();w.setSearch(QStringLiteral("not present"));
        QVERIFY(!binding->property("canSort").toBool());QCOMPARE(w.tasks()->rowCount(),count);
        // A state refresh while filtering used to strand the delegate at false.
        w.setInteractionActive(true);w.setInteractionActive(false);w.setSearch(QString());
        QVERIFY(binding->property("canSort").toBool());QCOMPARE(w.tasks()->rowCount(),count);
        QTest::qWait(300);QVERIFY(binding->property("canSort").toBool());QCOMPARE(w.tasks()->rowCount(),count);
    }
    void multiDayBandsSplitAndAllocateWithoutOverlap() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("bands.sqlite")));QVERIFY(daymark::test::awaitIdle(w));
        for(const auto& title:{QStringLiteral("trip"),QStringLiteral("overlap"),QStringLiteral("third"),QStringLiteral("fourth")}) {
            QVERIFY(w.saveEvent({{"title",title},{"startDate",QStringLiteral("2026-12-30")},{"endDate",QStringLiteral("2027-01-06")}}));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());
        }
        const auto days=w.calendarDaysFor(QStringLiteral("2027-01-01"),false);QVariantList segments;bool overflow=false;
        for(const auto& value:days){const auto day=value.toMap();segments.append(day.value("bands").toList());if(day.value("hiddenBands").toInt()>0)overflow=true;QVERIFY(day.value("bandLanes").toInt()<=3);}
        QCOMPARE(segments.size(),8);QVERIFY(overflow);
        for(const auto& a:segments){const auto x=a.toMap();QVERIFY(x.value("span").toInt()>0);QVERIFY(x.value("column").toInt()+x.value("span").toInt()<=7);
            for(const auto& b:segments){const auto y=b.toMap();if(x==y || x.value("week")!=y.value("week"))continue;
                const int maskX=((1<<x.value("span").toInt())-1)<<x.value("column").toInt(),maskY=((1<<y.value("span").toInt())-1)<<y.value("column").toInt();
                if(maskX&maskY)QVERIFY(x.value("lane")!=y.value("lane"));
            }
        }
        const auto first=segments.first().toMap();QCOMPARE(first.value("span").toInt(),5);QVERIFY(first.value("startsHere").toBool());QVERIFY(!first.value("endsHere").toBool());
        w.setSundayFirst(true);const auto sunday=w.calendarDaysFor(QStringLiteral("2027-01-01"),false);QCOMPARE(sunday.first().toMap().value("date").toString(),QStringLiteral("2026-12-27"));
        QVERIFY(w.saveEvent({{"title",QStringLiteral("midnight")},{"allDay",false},{"startDate",QStringLiteral("2027-01-02")},{"endDate",QStringLiteral("2027-01-03")},{"startTime",QStringLiteral("23:00")},{"endTime",QStringLiteral("00:00")},{"zone",w.systemTimeZone()}}));QVERIFY(daymark::test::awaitIdle(w));
        for(const auto& value:w.calendarDaysFor(QStringLiteral("2027-01-02"),true)){const auto day=value.toMap();for(const auto& event:day.value("events").toList())if(event.toMap().value("title")==QStringLiteral("midnight")){QCOMPARE(day.value("date").toString(),QStringLiteral("2027-01-02"));QVERIFY(!event.toMap().value("multiDay").toBool());}}
        QVERIFY(w.saveEvent({{"title",QStringLiteral("birthday")},{"startDate",QStringLiteral("2026-10-07")},{"endDate",QStringLiteral("2026-10-07")},{"repeatFrequency",QStringLiteral("YEARLY")},{"alertMinutes",1440}}));QVERIFY(daymark::test::awaitIdle(w));
        const auto recurring=w.recurringEvents();QCOMPARE(recurring.size(),1);QCOMPARE(recurring.first().toMap().value("title").toString(),QStringLiteral("birthday"));QVERIFY(recurring.first().toMap().value("ruleLabel").toString().contains(QStringLiteral("年")));
    }
    void menuAvailabilityReusesTenThousandVisibleTasks() {
        QTemporaryDir dir;const auto path=dir.filePath(QStringLiteral("menu-benchmark.sqlite"));
        {SqliteDatabase db;QVERIFY(db.open(path).ok());auto connection=db.connection();QVERIFY(connection.transaction());QSqlQuery query(connection);query.prepare(QStringLiteral("INSERT INTO tasks(id,title,planning_state,today_focus,sort_order,created_at_utc,updated_at_utc) VALUES(?,?,'ACTIVE',1,?,?,?)"));const auto now=QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
        for(int i=0;i<10000;++i){query.bindValue(0,QStringLiteral("menu-%1").arg(i));query.bindValue(1,QStringLiteral("menu item"));query.bindValue(2,i);query.bindValue(3,now);query.bindValue(4,now);QVERIFY(query.exec());}QVERIFY(connection.commit());}
        TaskWorkspace w;w.start(path);QTRY_VERIFY_WITH_TIMEOUT(!w.busy(),10000);QVERIFY(w.ready());w.setView(QStringLiteral("today"));QCOMPARE(w.tasks()->rowCount(),10000);
        const auto id=w.tasks()->data(w.tasks()->index(9999),TaskListModel::Id).toString();QElapsedTimer timer;timer.start();
        for(int i=0;i<50;++i){QVERIFY(w.canMoveTask(id,-1));QVERIFY(!w.canMoveTask(id,1));}
        const auto micros=timer.nsecsElapsed()/1000.0;qInfo()<<"10k menu availability, 50 open pairs, mean us:"<<micros/50.0;QVERIFY2(micros<500000,"Repeated menu availability exceeded 10 ms per pair");
        QList<qint64> navigation;
        for(int i=0;i<8;++i){timer.restart();w.setView(i%2?QStringLiteral("today"):QStringLiteral("all"));const auto elapsed=timer.nsecsElapsed();if(i>1)navigation.append(elapsed);QCOMPARE(w.todayTasks()->rowCount(),10000);}
        std::sort(navigation.begin(),navigation.end());qInfo()<<"PERF navigation tasks=10000 median_us="<<navigation[navigation.size()/2]/1000.0;
    }
    void catalogCreationReturnsIdentityAndKeepsTaskUnchanged() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("create.sqlite")));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());
        QVERIFY(w.createTask(QStringLiteral("draft owner")));QVERIFY(daymark::test::awaitIdle(w));const auto id=w.tasks()->data(w.tasks()->index(0),TaskListModel::Id).toString();const auto before=w.task(id);
        QSignalSpy saved(&w,&TaskWorkspace::catalogSaved);QVERIFY(w.saveCatalog({{"kind",QStringLiteral("tag")},{"title",QStringLiteral("here")}}));QVERIFY(daymark::test::awaitIdle(w));
        QCOMPARE(saved.size(),1);const auto tag=w.catalogOf(QStringLiteral("tag")).first().toMap();QCOMPARE(saved.first().at(0).toString(),tag.value("id").toString());QCOMPARE(saved.first().at(1).toString(),QStringLiteral("tag"));QCOMPARE(w.task(id),before);
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("tag")},{"title",QStringLiteral("here")}}));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QCOMPARE(saved.size(),1);QCOMPARE(w.task(id),before);
    }
    void navigationSectionPreferencesPersistIndependently() {
        QTemporaryDir dir;const auto path=dir.filePath(QStringLiteral("navigation.sqlite"));
        {TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));
            for(const auto& key:{QStringLiteral("sidebarTasksExpanded"),QStringLiteral("sidebarPlanningExpanded"),QStringLiteral("sidebarLibraryExpanded"),QStringLiteral("sidebarTagsExpanded")})QVERIFY(w.preferences().value(key).toBool());
            QVERIFY(w.setPreference(QStringLiteral("sidebarTasksExpanded"),false));QVERIFY(w.setPreference(QStringLiteral("sidebarLibraryExpanded"),false));QVERIFY(!w.setPreference(QStringLiteral("sidebarPlanningExpanded"),2));}
        TaskWorkspace restored;restored.start(path);QVERIFY(daymark::test::awaitIdle(restored));
        QVERIFY(!restored.preferences().value("sidebarTasksExpanded").toBool());QVERIFY(restored.preferences().value("sidebarPlanningExpanded").toBool());QVERIFY(!restored.preferences().value("sidebarLibraryExpanded").toBool());
        QVERIFY(restored.createTask(QStringLiteral("validation")));QVERIFY(daymark::test::awaitIdle(restored));const auto item=restored.tasks()->items().first();
        QVERIFY(!restored.saveTaskWithDetails(item.id,item.rowVersion,item.title,QString(),QStringLiteral("ACTIVE"),QString(),QString(),true,{{"remindAtLocal",QStringLiteral("invalid")}}));
        QVERIFY(restored.validationError());restored.clearError();QVERIFY(!restored.validationError());restored.settingsFailed();QVERIFY(!restored.validationError());QVERIFY(!restored.errorText().isEmpty());
    }
    void appearancePreferencesPersistAndRejectInvalidValues() {
        QTemporaryDir dir;const auto path=dir.filePath(QStringLiteral("appearance.sqlite"));
        {TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w,true));
            QVERIFY(w.preferences().value("compact").toBool());
            for(const auto& key:{QStringLiteral("reduceMotion"),QStringLiteral("highContrast")}) {
                QVERIFY(!w.preferences().value(key).toBool());
                QVERIFY(!w.setPreference(key,QStringLiteral("yes")));
                QVERIFY(w.setPreference(key,true));
            }
            QVERIFY(w.setPreference(QStringLiteral("compact"),false));QVERIFY(daymark::test::awaitIdle(w));
            QVERIFY(!w.preferences().value("compact").toBool());
        }
        TaskWorkspace restored;restored.start(path);QVERIFY(daymark::test::awaitIdle(restored,true));
        QVERIFY(restored.preferences().value("reduceMotion").toBool());
        QVERIFY(restored.preferences().value("highContrast").toBool());
        QVERIFY(!restored.preferences().value("compact").toBool());
    }
    void calendarOccurrenceOrderAndReadOnlyPreview() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("browse.sqlite")));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());
        QVariantMap event{{"title",QStringLiteral("later weekly")},{"allDay",false},{"startDate",w.dateOffset(-7)},{"endDate",w.dateOffset(-7)},{"startTime",QStringLiteral("16:00")},{"endTime",QStringLiteral("17:00")},{"zone",w.systemTimeZone()},{"repeatFrequency",QStringLiteral("WEEKLY")},{"alertMinutes",15}};
        QVERIFY(w.saveEvent(event));QVERIFY(daymark::test::awaitIdle(w));
        event.insert("title",QStringLiteral("earlier once"));event.insert("startDate",w.dateOffset(0));event.insert("endDate",w.dateOffset(0));event.insert("startTime",QStringLiteral("09:00"));event.insert("endTime",QStringLiteral("10:00"));event.insert("repeatFrequency",QStringLiteral("NONE"));
        QVERIFY(w.saveEvent(event));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.saveEvent({{"title",QStringLiteral("all day")},{"startDate",w.dateOffset(0)},{"endDate",w.dateOffset(0)}}));QVERIFY(daymark::test::awaitIdle(w));
        QVariantList events;for(const auto& day:w.calendarDaysFor(w.dateOffset(0),false))if(day.toMap().value("date")==w.dateOffset(0))events=day.toMap().value("events").toList();
        QCOMPARE(events.size(),3);QCOMPARE(events[0].toMap().value("title").toString(),QStringLiteral("all day"));QCOMPARE(events[1].toMap().value("title").toString(),QStringLiteral("earlier once"));QCOMPARE(events[2].toMap().value("title").toString(),QStringLiteral("later weekly"));
        const auto instance=events[2].toMap();const auto id=instance.value("taskId").toString(),key=instance.value("occurrenceKey").toString();
        const auto snapshot=w.calendarEvent(id);const auto preview=w.calendarEventPreview(id,key);const auto timeline=preview.value("timeline").toMap();QVERIFY(timeline.value("start").toDouble()>=0);QVERIFY(timeline.value("end").toDouble()<=1);QVERIFY(timeline.value("start").toDouble()<timeline.value("end").toDouble());QCOMPARE(preview.value("startDate").toString(),w.dateOffset(0));QVERIFY(preview.value("scopeLabel").toString().contains(QStringLiteral("本次")));QVERIFY(preview.value("alertLabel").toString().contains(QStringLiteral("15")));
        QCOMPARE(w.calendarEvent(id),snapshot);QVERIFY(w.calendarEventPreview(id,QStringLiteral("invalid")).isEmpty());QVERIFY(w.calendarEventPreview(QStringLiteral("missing"),key).isEmpty());
        QCOMPARE(w.calendarEventPreview(id).value("startDate"),instance.value("startDate"));
        auto changed=snapshot;changed.insert("startTime",QStringLiteral("18:00"));changed.insert("endTime",QStringLiteral("19:00"));QVERIFY(w.saveEvent(changed));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.calendarEventPreview(id,key).isEmpty());
        const auto latest=w.calendarEvent(id);QVERIFY(w.deleteEvent(id,latest.value("rowVersion").toLongLong()));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.calendarEventPreview(id).isEmpty());
    }
    void independentCalendarSharesDataWithoutChangingMainView() {
        QTemporaryDir dir;const auto path=dir.filePath(QStringLiteral("calendar.sqlite"));
        {TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());
        w.setView(QStringLiteral("today"));const auto title=w.calendarTitle();
        QCOMPARE(w.calendarDaysFor(QStringLiteral("2028-02-29"),false).size(),42);
        QCOMPARE(w.calendarDaysFor(QStringLiteral("2028-02-29"),true).size(),7);
        QCOMPARE(w.shiftCalendar(QStringLiteral("2028-01-31"),1,false),QStringLiteral("2028-02-29"));
        QVERIFY(w.calendarDaysFor(QStringLiteral("invalid"),false).isEmpty());
        QVERIFY(w.createForDate(QStringLiteral("shared calendar item"),w.dateOffset(0)));QVERIFY(daymark::test::awaitIdle(w));
        bool found=false;for(const auto& day:w.calendarDaysFor(w.dateOffset(0),false))for(const auto& item:day.toMap().value(QStringLiteral("entries")).toList())if(item.toMap().value(QStringLiteral("title")).toString()==QStringLiteral("shared calendar item"))found=true;
        QVERIFY(found);QCOMPARE(w.view(),QStringLiteral("today"));QCOMPARE(w.calendarTitle(),title);
        QVERIFY(w.setPreference(QStringLiteral("desktopCalendarVisible"),true));
        QVERIFY(w.setPreference(QStringLiteral("desktopCalendarOpacity"),70));
        QVERIFY(!w.setPreference(QStringLiteral("desktopCalendarOpacity"),49));
        QVERIFY(!w.setPreference(QStringLiteral("desktopCalendarOpacity"),101));}
        TaskWorkspace restored;restored.start(path);QVERIFY(daymark::test::awaitIdle(restored));QVERIFY(restored.preferences().value(QStringLiteral("desktopCalendarVisible")).toBool());QCOMPARE(restored.preferences().value(QStringLiteral("desktopCalendarOpacity")).toInt(),70);
    }
    void navigationSeparatesOwnershipHierarchyFromTags() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("navigation.sqlite")));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("area")},{"title",QStringLiteral("work")}}));QVERIFY(daymark::test::awaitIdle(w));
        const auto area=w.catalogOf(QStringLiteral("area")).first().toMap().value("id").toString();
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("project")},{"title",QStringLiteral("release")},{"parentId",area}}));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("project")},{"title",QStringLiteral("independent")}}));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("tag")},{"title",QStringLiteral("phone")}}));QVERIFY(daymark::test::awaitIdle(w));
        const auto entries=w.navigationCatalog();QCOMPARE(entries.size(),3);
        QCOMPARE(entries[0].toMap().value("id").toString(),area);QCOMPARE(entries[0].toMap().value("depth").toInt(),0);
        QCOMPARE(entries[1].toMap().value("title").toString(),QStringLiteral("release"));QCOMPARE(entries[1].toMap().value("depth").toInt(),1);
        QCOMPARE(entries[2].toMap().value("title").toString(),QStringLiteral("independent"));QCOMPARE(entries[2].toMap().value("depth").toInt(),0);
        QCOMPARE(w.catalogOf(QStringLiteral("tag")).size(),1);
        auto project=w.catalogOf(QStringLiteral("project")).first().toMap();project.insert(QStringLiteral("status"),QStringLiteral("COMPLETED"));QVERIFY(w.saveCatalog(project));QVERIFY(daymark::test::awaitIdle(w));
        QCOMPARE(w.navigationCatalog().size(),2);QCOMPARE(w.catalogOf(QStringLiteral("project")).size(),2);
        QVERIFY(w.setPreference(QStringLiteral("sidebarTagsExpanded"),false));
        TaskWorkspace restored;restored.start(dir.filePath(QStringLiteral("navigation.sqlite")));QVERIFY(daymark::test::awaitIdle(restored));QVERIFY(!restored.preferences().value("sidebarTagsExpanded").toBool());
    }
    void backgroundMaintenanceWaitsForPointerInteraction() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("interaction.sqlite")));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());
        w.setView(QStringLiteral("today"));QVERIFY(w.createTask(QStringLiteral("drag remains enabled")));QVERIFY(daymark::test::awaitIdle(w));
        const auto before=w.tasks()->data(w.tasks()->index(0),TaskListModel::Id).toString();
        QSignalSpy operations(&w,&TaskWorkspace::operationFinished);
        QSignalSpy uiState(&w,&TaskWorkspace::stateChanged);
        QSignalSpy gestures(&w,&TaskWorkspace::interactionActiveChanged);
        w.setInteractionActive(true);QVERIFY(w.interactionActive());
        QCOMPARE(gestures.count(),1);QVERIFY(uiState.isEmpty()); // A press must not re-enter delegate enabled bindings.
        for(int i=0;i<10;++i)w.refreshClock();
        QTest::qWait(30);QVERIFY(!w.busy());QVERIFY(w.taskReorderingAllowed());QVERIFY(operations.isEmpty());
        const auto clockUpdates=uiState.count();
        w.setInteractionActive(false);QCOMPARE(gestures.count(),2);QCOMPARE(uiState.count(),clockUpdates);QTRY_VERIFY(!operations.isEmpty());QVERIFY(daymark::test::awaitIdle(w));
        QCOMPARE(operations.count(),1);QCOMPARE(operations.first()[0].toString(),QStringLiteral("maintenance"));QVERIFY(operations.first()[1].toBool());
        QCOMPARE(w.tasks()->data(w.tasks()->index(0),TaskListModel::Id).toString(),before);
    }
    void refreshDuringWriteIsCoalescedAndPreservesValidationError() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("recovery.sqlite")));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());
        QSignalSpy operations(&w,&TaskWorkspace::operationFinished);
        bool sawBackground=false;
        connect(&w,&TaskWorkspace::stateChanged,&w,[&]{if(w.backgroundBusy())sawBackground=true;});
        QVERIFY(w.createTask(QStringLiteral("accepted before wake")));QVERIFY(w.busy());
        QVERIFY(!w.backgroundBusy());
        for(int i=0;i<100;i++)w.refreshClock();
        QVERIFY(daymark::test::awaitIdle(w));QTRY_VERIFY(operations.count()>=2);
        int maintained=0;for(const auto& args:operations)if(args[0].toString()==QStringLiteral("maintenance")){QVERIFY(args[1].toBool());++maintained;}
        QCOMPARE(maintained,1);QVERIFY(sawBackground);QVERIFY(!w.backgroundBusy());QCOMPARE(w.tasks()->rowCount(),1);
        const auto id=w.tasks()->data(w.tasks()->index(0),TaskListModel::Id).toString();const auto task=w.task(id);
        QVERIFY(w.saveTask(id,task.value(QStringLiteral("rowVersion")).toLongLong(),QStringLiteral(""),QString(),QStringLiteral("INBOX"),QString(),QString(),false));QVERIFY(daymark::test::awaitIdle(w));
        const auto error=w.errorText();QVERIFY(!error.isEmpty());operations.clear();w.refreshClock();
        QTRY_VERIFY(!operations.isEmpty());QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.errorText(),error);QCOMPARE(w.task(id),task);
    }
    void unifiedEditorCommitsOneVersionOrNothing() {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("unified.sqlite")));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());
        QVERIFY(w.createTask(QStringLiteral("original")));QVERIFY(daymark::test::awaitIdle(w));
        const auto id=w.tasks()->data(w.tasks()->index(0),TaskListModel::Id).toString();const auto initial=w.task(id);
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("project")},{"title",QStringLiteral("project")}}));QVERIFY(daymark::test::awaitIdle(w));
        const auto project=w.catalogOf(QStringLiteral("project")).first().toMap().value(QStringLiteral("id")).toString();
        QVERIFY(w.saveCatalog({{"kind",QStringLiteral("tag")},{"title",QStringLiteral("tag")}}));QVERIFY(daymark::test::awaitIdle(w));
        const auto tag=w.catalogOf(QStringLiteral("tag")).first().toMap().value(QStringLiteral("id")).toString();
        QVariantMap details{{"projectId",project},{"areaId",QString()},{"headingId",QString()},{"tagIds",QStringList{tag}},
            {"important",true},{"remindAtLocal",QString()}};
        const auto version=initial.value(QStringLiteral("rowVersion")).toLongLong();
        QVERIFY(w.saveTaskWithDetails(id,version,QStringLiteral("together"),QStringLiteral("notes"),QStringLiteral("ACTIVE"),w.dateOffset(0),w.dateOffset(2),false,details));
        QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());const auto saved=w.task(id);
        QCOMPARE(saved.value(QStringLiteral("rowVersion")).toLongLong(),version+1);QCOMPARE(saved.value(QStringLiteral("title")).toString(),QStringLiteral("together"));
        QCOMPARE(saved.value(QStringLiteral("projectId")).toString(),project);QCOMPARE(saved.value(QStringLiteral("tagIds")).toStringList(),QStringList{tag});
        QVERIFY(saved.value(QStringLiteral("important")).toBool());
        const auto currentVersion=saved.value(QStringLiteral("rowVersion")).toLongLong();
        auto invalid=details;invalid.insert(QStringLiteral("remindAtLocal"),QStringLiteral("invalid"));
        QVERIFY(!w.saveTaskWithDetails(id,currentVersion,QStringLiteral("must not change"),QString(),QStringLiteral("ACTIVE"),w.dateOffset(0),w.dateOffset(2),false,invalid));QCOMPARE(w.task(id),saved);
        QVERIFY(w.saveTaskWithDetails(id,currentVersion,QStringLiteral("must not change"),QString(),QStringLiteral("ACTIVE"),QStringLiteral("2026-02-31"),w.dateOffset(2),false,details));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.task(id),saved);
        invalid=details;invalid.insert(QStringLiteral("tagIds"),QStringList{QStringLiteral("missing")});
        QVERIFY(w.saveTaskWithDetails(id,currentVersion,QStringLiteral("must not change"),QString(),QStringLiteral("ACTIVE"),w.dateOffset(0),w.dateOffset(2),false,invalid));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.task(id),saved);
        QVERIFY(w.saveTaskWithDetails(id,version,QStringLiteral("stale"),QString(),QStringLiteral("ACTIVE"),w.dateOffset(0),w.dateOffset(2),false,details));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.task(id),saved);
        w.reload();QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.task(id),saved);
        for(const auto& view:{QStringLiteral("today"),QStringLiteral("anytime"),QStringLiteral("inbox"),QStringLiteral("upcoming")}) {
            w.setView(view);
            for(int row=0;row<w.tasks()->rowCount();++row) {
                const auto index=w.tasks()->index(row);
                const int role=view==QStringLiteral("today") ? TaskListModel::Section : view==QStringLiteral("anytime") ? TaskListModel::ContextGroup : view==QStringLiteral("upcoming") ? TaskListModel::StartOn : 0;
                QCOMPARE(w.tasks()->data(index,TaskListModel::ViewSection).toString(),role ? w.tasks()->data(index,role).toString() : QString());
            }
        }
    }
    void localEventsCalendarAndRelationsPersist() {
        QTemporaryDir dir;const auto path=dir.filePath(QStringLiteral("calendar.sqlite"));QString taskId,eventId;
        {
            TaskWorkspace w;w.start(path);QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());
            w.setView(QStringLiteral("today"));QVERIFY(w.createForDate(QStringLiteral("prepare"),w.dateOffset(0)));QVERIFY(daymark::test::awaitIdle(w));
            taskId=w.tasks()->data(w.tasks()->index(0),TaskListModel::Id).toString();QVERIFY(!taskId.isEmpty());
            QVariantMap e{{"title",QStringLiteral("review")},{"allDay",true},{"startDate",w.dateOffset(0)},{"endDate",w.dateOffset(0)},{"links",QVariantList{QVariantMap{{"taskId",taskId},{"role",QStringLiteral("followup")}}}}};
            QVERIFY(w.saveEvent(e));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());QCOMPARE(w.calendarEvents().size(),1);
            auto saved=w.calendarEvents().first().toMap();eventId=saved.value(QStringLiteral("eventId")).toString();QCOMPARE(w.eventsForTask(taskId).size(),1);
            w.setView(QStringLiteral("month"));bool found=false;for(const auto& value:w.calendarDays()){const auto day=value.toMap();if(day.value(QStringLiteral("date"))==w.dateOffset(0)){QCOMPARE(day.value(QStringLiteral("entries")).toList().size(),1);QCOMPARE(day.value(QStringLiteral("events")).toList().size(),1);found=true;}}QVERIFY(found);
            saved.insert(QStringLiteral("title"),QStringLiteral("changed"));QVERIFY(w.saveEvent(saved));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());
            QVERIFY(w.saveEvent(saved));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QCOMPARE(w.calendarEvent(eventId).value(QStringLiteral("title")).toString(),QStringLiteral("changed"));
            auto task=w.task(taskId);QVERIFY(w.changeState(taskId,task.value(QStringLiteral("rowVersion")).toLongLong(),QStringLiteral("complete")));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.calendarEvents().size(),1);
            auto current=w.calendarEvent(eventId);QVERIFY(w.deleteEvent(eventId,current.value(QStringLiteral("rowVersion")).toLongLong()));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.calendarEvents().isEmpty());QVERIFY(w.canUndoEvent());QVERIFY(!w.task(taskId).isEmpty());
            QVERIFY(w.undoEventDelete());QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.eventsForTask(taskId).size(),1);
            current=w.calendarEvent(eventId);current.insert(QStringLiteral("allDay"),false);current.insert(QStringLiteral("zone"),QStringLiteral("invalid"));QVERIFY(w.saveEvent(current));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(!w.errorText().isEmpty());QVERIFY(w.calendarEvent(eventId).value(QStringLiteral("allDay")).toBool());
            current.insert(QStringLiteral("zone"),QStringLiteral("UTC"));current.insert(QStringLiteral("startTime"),QStringLiteral("09:00:12.123"));current.insert(QStringLiteral("endTime"),QStringLiteral("10:00:20.456"));QVERIFY(w.saveEvent(current));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.errorText().isEmpty());current=w.calendarEvent(eventId);QCOMPARE(current.value(QStringLiteral("startTime")).toString(),QStringLiteral("09:00:12.123"));current.insert(QStringLiteral("notes"),QStringLiteral("precision preserved"));QVERIFY(w.saveEvent(current));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(w.calendarEvent(eventId).value(QStringLiteral("startTime")).toString(),QStringLiteral("09:00:12.123"));
        }
        TaskWorkspace reopened;reopened.start(path);QVERIFY(daymark::test::awaitIdle(reopened));QVERIFY(reopened.ready());QCOMPARE(reopened.calendarEvents().size(),1);QCOMPARE(reopened.eventsForTask(taskId).size(),1);
    }
    void visibleSelectionProjectionScalesWithoutFullTaskMaps()
    {
        for(const int count:{100,1000,10000}){
            TaskListModel model;QList<Task> tasks;tasks.reserve(count);
            for(int i=0;i<count;++i){Task task;task.id=QString::number(i);task.title=QStringLiteral("synthetic");task.notes=QString(2000,QLatin1Char('x'));task.rowVersion=i+1;tasks.append(task);}
            model.replace(tasks,QDate(2026,10,26));QElapsedTimer timer;timer.start();const auto selected=model.selectionEntries(0,count-1);qInfo()<<"UX37 minimal selection"<<count<<"entries ms="<<timer.nsecsElapsed()/1000000.0;
            QCOMPARE(selected.size(),count);QCOMPARE(selected.first().toMap().size(),2);QCOMPARE(selected.last().toMap().value("taskId").toString(),QString::number(count-1));QCOMPARE(selected.last().toMap().value("rowVersion").toLongLong(),qint64(count));QCOMPARE(model.selectionEntries(count,count+10).size(),0);QCOMPARE(model.selectionEntries(-10,1).size(),2);
        }
    }
    void candidatePreferencesAndBatchCommandsPersist()
    {
        QTemporaryDir dir;const auto path=dir.filePath(QStringLiteral("batch.sqlite"));QString id;
        {
            TaskWorkspace workspace;workspace.start(path);QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(workspace.ready());
            QVERIFY(workspace.setPreference(QStringLiteral("backupDays"),7));
            QVERIFY(!workspace.setPreference(QStringLiteral("backupDays"),2));
            workspace.setView(QStringLiteral("today"));QVERIFY(workspace.createTask(QStringLiteral("reschedule")));QVERIFY(daymark::test::awaitIdle(workspace));
            const auto task=workspace.tasks()->data(workspace.tasks()->index(0),TaskListModel::Id).toString();id=task;
            QVariantList selected{workspace.task(id)};
            QVERIFY(workspace.batchTasks(selected,QStringLiteral("start"),workspace.dateOffset(2)));QVERIFY(daymark::test::awaitIdle(workspace));
            QVERIFY(workspace.errorText().isEmpty());QCOMPARE(workspace.task(id).value(QStringLiteral("startOn")).toString(),workspace.dateOffset(2));
            QCOMPARE(workspace.todayTasks()->rowCount(),0);
            QVERIFY(workspace.batchTasks(selected,QStringLiteral("complete"),{}));QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(!workspace.errorText().isEmpty());
            QCOMPARE(workspace.task(id).value(QStringLiteral("taskStatus")).toString(),QStringLiteral("OPEN"));
            selected={workspace.task(id)};QVERIFY(workspace.batchTasks(selected,QStringLiteral("complete"),{}));QVERIFY(daymark::test::awaitIdle(workspace));
            QCOMPARE(workspace.task(id).value(QStringLiteral("taskStatus")).toString(),QStringLiteral("COMPLETED"));
        }
        TaskWorkspace reopened;reopened.start(path);QVERIFY(daymark::test::awaitIdle(reopened));
        QCOMPARE(reopened.preferences().value(QStringLiteral("backupDays")).toInt(),7);
        QCOMPARE(reopened.task(id).value(QStringLiteral("taskStatus")).toString(),QStringLiteral("COMPLETED"));
    }
    void commandsUpdateBothModelsOnlyAfterCommit()
    {
        QTemporaryDir dir; TaskWorkspace workspace;
        QAbstractItemModelTester tester(workspace.tasks(),QAbstractItemModelTester::FailureReportingMode::QtTest);
        QAbstractItemModelTester todayTester(workspace.todayTasks(),QAbstractItemModelTester::FailureReportingMode::QtTest);
        workspace.start(dir.filePath(QStringLiteral("tasks.sqlite")));
        QTRY_VERIFY_WITH_TIMEOUT(!workspace.busy(),10000); QVERIFY(workspace.ready());
        workspace.setView(QStringLiteral("today"));
        QVERIFY(workspace.createTask(QStringLiteral("   ")));
        QVERIFY(daymark::test::awaitIdle(workspace)); QCOMPARE(workspace.tasks()->rowCount(),0); QVERIFY(!workspace.errorText().isEmpty());
        for(int i=0;i<20;++i) {QVERIFY(workspace.createTask(QStringLiteral("Today %1").arg(i))); QVERIFY(daymark::test::awaitIdle(workspace));}
        QCOMPARE(workspace.tasks()->rowCount(),20); QCOMPARE(workspace.todayTasks()->rowCount(),20);
        const auto first=workspace.tasks()->index(0);
        const auto id=workspace.tasks()->data(first,TaskListModel::Id).toString();
        auto task=workspace.task(id);
        QVERIFY(workspace.saveTask(id,task.value("rowVersion").toLongLong(),QStringLiteral("edit"),QString(),QStringLiteral("ACTIVE"),QStringLiteral("2026-02-30"),QString(),true));
        QVERIFY(daymark::test::awaitIdle(workspace)); QCOMPARE(workspace.task(id),task); QVERIFY(!workspace.errorText().isEmpty());
        QVERIFY(workspace.changeState(id,task.value("rowVersion").toLongLong(),QStringLiteral("complete")));
        QVERIFY(daymark::test::awaitIdle(workspace)); QCOMPARE(workspace.tasks()->rowCount(),19); QCOMPARE(workspace.todayTasks()->rowCount(),19);
        workspace.setView(QStringLiteral("logbook")); QCOMPARE(workspace.tasks()->rowCount(),1);
        task=workspace.task(id);
        QVERIFY(workspace.changeState(id,task.value("rowVersion").toLongLong(),QStringLiteral("delete")));
        QVERIFY(daymark::test::awaitIdle(workspace)); QCOMPARE(workspace.tasks()->rowCount(),0); QVERIFY(workspace.canUndo());
        QVERIFY(workspace.undoDelete()); QVERIFY(daymark::test::awaitIdle(workspace)); QCOMPARE(workspace.tasks()->rowCount(),1);
        QVERIFY(workspace.createBackup());QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(!workspace.infoText().isEmpty());
    }
    void shutdownDrainsAcceptedWriteAndReloadPersists()
    {
        QTemporaryDir dir;const auto path=dir.filePath(QStringLiteral("tasks.sqlite"));
        {
            TaskWorkspace workspace;workspace.start(path);QVERIFY(daymark::test::awaitIdle(workspace));QVERIFY(workspace.ready());
            QVERIFY(workspace.createTask(QStringLiteral("drain on exit")));
        }
        SqliteDatabase db;QVERIFY(db.open(path).ok());TaskRepository repo(db.connection());
        QCOMPARE(repo.all().value.size(),1);QCOMPARE(repo.all().value.first().title,QStringLiteral("drain on exit"));
    }
    void manualOrderAndEveningDropPersist()
    {
        QTemporaryDir dir;TaskWorkspace w;w.start(dir.filePath(QStringLiteral("order.sqlite")));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.ready());w.setView(QStringLiteral("today"));
        for(const auto& title:{QStringLiteral("a"),QStringLiteral("b"),QStringLiteral("c")}){QVERIFY(w.createTask(title));QVERIFY(daymark::test::awaitIdle(w));}
        const auto id=[&](int i){return w.tasks()->data(w.tasks()->index(i),TaskListModel::Id).toString();};
        const auto first=id(0),last=id(2);
        QVERIFY(!w.canMoveTask(first,-1));QVERIFY(!w.canMoveTask(last,1));QVERIFY(w.canMoveTask(first,1));QCOMPARE(w.taskIndex(first),0);QCOMPARE(w.taskIndex(QStringLiteral("missing")),-1);
        w.setIncludeCompleted(true);QVERIFY(!w.canMoveTask(first,1));w.setIncludeCompleted(false);
        w.setSearch(QStringLiteral("a"));QVERIFY(!w.canMoveTask(first,1));QVERIFY(!w.moveTask(first,1));w.setSearch(QString());
        w.setTagFilter(QStringLiteral("missing"));QVERIFY(!w.canMoveTask(first,1));w.setTagFilter(QString());
        w.setProjectFilter(QStringLiteral("missing"));QVERIFY(!w.canMoveTask(first,1));w.setProjectFilter(QString());
        w.setView(QStringLiteral("upcoming"));QVERIFY(!w.canMoveTask(first,1));w.setView(QStringLiteral("today"));
        QVERIFY(w.moveTask(first,1));QVERIFY(daymark::test::awaitIdle(w));QCOMPARE(id(1),first);
        auto map=w.task(last);QVERIFY(w.saveDetails(last,map.value(QStringLiteral("rowVersion")).toLongLong(),{{QStringLiteral("evening"),true}}));QVERIFY(daymark::test::awaitIdle(w));
        QVERIFY(!w.canMoveTask(first,1)); // Different Today sections cannot be swapped by an arrow action.
        QVERIFY(w.dropTask(first,last));QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.task(first).value(QStringLiteral("evening")).toBool());
        w.reload();QVERIFY(daymark::test::awaitIdle(w));QVERIFY(w.task(first).value(QStringLiteral("evening")).toBool());
        w.setView(QStringLiteral("anytime"));QCOMPARE(id(0),first); // Today order is independent of base order.
        QVERIFY(!w.taskReorderingAllowed());QVERIFY(!w.dropTask(last,first));
        w.setView(QStringLiteral("today"));QVERIFY(w.taskReorderingAllowed());w.setIncludeCompleted(true);QVERIFY(!w.taskReorderingAllowed());QVERIFY(!w.dropTask(last,first));w.setIncludeCompleted(false);
        w.setTagFilter(QStringLiteral("missing"));QVERIFY(!w.dropTask(last,first));w.setTagFilter(QString());
        QVERIFY(w.createTask("timed afternoon"));QVERIFY(daymark::test::awaitIdle(w));QString timed;for(const auto& task:w.tasks()->items())if(task.title=="timed afternoon")timed=task.id;QVERIFY(!timed.isEmpty());const QVariantMap schedule{{"allDay",false},{"startDate",w.dateOffset(0)},{"endDate",w.dateOffset(0)},{"startTime","14:00"},{"endTime","15:00"},{"zone",w.systemTimeZone()}};QVERIFY(w.saveDetails(timed,w.task(timed).value("rowVersion").toLongLong(),{{"schedule",schedule}}));QVERIFY(daymark::test::awaitIdle(w));const auto before=w.task(timed);QVERIFY(!w.dropTask(timed,first));QCOMPARE(w.task(timed),before);

    }
};
QTEST_GUILESS_MAIN(TaskWorkspaceTest)
#include "TaskWorkspaceTest.moc"
