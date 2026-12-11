#include "persistence/SqliteDatabase.h"
#include "persistence/TaskRepository.h"
#include "services/TaskService.h"
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>

using namespace daymark;

class FixedClock final : public IClock {
public:
    QDate localToday() const override { return {2026,10,22}; }
    QDateTime nowUtc() const override { return QDateTime(QDate(2026,10,22),QTime(8,0),QTimeZone::UTC); }
};

class TaskServiceTest : public QObject {
    Q_OBJECT
    static Result<Task> legacyChild(TaskRepository& repo,TaskService& service,const QString& parentId) {
        auto task=service.create("nested","anytime");if(!task.ok())return task;
        task.value.parentTaskId=parentId;
        return repo.update(task.value,task.value.rowVersion);
    }
private slots:
    void recognizedInputIsAtomicAndKeepsLiteralCreation() {
        QTemporaryDir directory;SqliteDatabase database;QVERIFY(database.open(directory.filePath("input.sqlite")).ok());
        TaskRepository repository(database.connection());FixedClock clock;TaskService service(repository,clock);
        const auto literal=service.create("明天15点联系客户");QVERIFY(literal.ok());QVERIFY(!literal.value.startOn);QVERIFY(literal.value.remindAtUtc.isEmpty());
        const auto recognized=service.createFromInput("明天15点联系客户","today");QVERIFY2(recognized.ok(),qPrintable(recognized.error.key));
        QCOMPARE(recognized.value.startOn.value(),clock.localToday().addDays(1));QVERIFY(!recognized.value.remindAtUtc.isEmpty());QVERIFY(!recognized.value.schedule);QCOMPARE(recognized.value.title,QStringLiteral("明天15点联系客户"));
        const auto unclear=service.createFromInput("明天或后天联系客户","today");QVERIFY(!unclear.ok());QCOMPARE(unclear.error.key,QStringLiteral("timeInputNeedsChoice"));
        const auto ignored=service.createFromInput("明天15点联系客户","today",{},true);QVERIFY(ignored.ok());QCOMPARE(ignored.value.startOn.value(),clock.localToday());QVERIFY(ignored.value.remindAtUtc.isEmpty());
        const auto deadline=service.createFromInput("2026-10-22前提交","upcoming");QVERIFY(deadline.ok());QVERIFY(!deadline.value.startOn);QCOMPARE(deadline.value.deadlineOn.value(),clock.localToday());
        TaskTimeOverride manual{clock.localToday().addDays(2),QTime(9,30),"planned",true};
        const auto changed=service.createFromInput("明天15点联系客户","today",{},false,{},manual);QVERIFY(changed.ok());QCOMPARE(changed.value.startOn.value(),manual.date);
        const auto soon=service.createFromInput("1分钟后取快递","inbox");QVERIFY(soon.ok());
        const auto early=repository.claimDueReminders(clock.nowUtc().toString(Qt::ISODateWithMs));QVERIFY(early.ok());QVERIFY(early.value.isEmpty());
        const auto dueAt=clock.nowUtc().addSecs(61).toString(Qt::ISODateWithMs);
        const auto due=repository.claimDueReminders(dueAt);QVERIFY(due.ok());QCOMPARE(due.value.size(),1);QCOMPARE(due.value.first().id,soon.value.id);
        const auto again=repository.claimDueReminders(dueAt);QVERIFY(again.ok());QVERIFY(again.value.isEmpty());
        QSqlQuery query(database.connection());QVERIFY(query.exec("SELECT count(*) FROM tasks"));QVERIFY(query.next());const auto before=query.value(0).toInt();query.finish();
        QVERIFY(query.exec("CREATE TRIGGER fail_input_reminder BEFORE UPDATE ON tasks WHEN NEW.remind_at_utc IS NOT NULL AND NEW.remind_at_utc <> '' BEGIN SELECT RAISE(ABORT, 'synthetic'); END"));
        const auto failed=service.createFromInput("明天15点失败","today");QVERIFY(!failed.ok());
        QVERIFY(query.exec("SELECT count(*) FROM tasks"));QVERIFY(query.next());QCOMPARE(query.value(0).toInt(),before);
    }
    void completedFiltersIntersectTagsAndEveryCategoryOwnership()
    {
        const QDate today(2026,11,5);QList<Task> tasks;
        for(const auto& id:QStringList{"direct","child","other","untagged","open","cancelled","deleted"}){
            Task task;task.id=id;task.title="review";task.status="COMPLETED";task.completedAtUtc="2026-11-05T00:00:00.000Z";
            task.tagIds={"tag-a"};task.projectId="root";
            if(id=="direct"){task.projectId.clear();task.areaId="root";}
            if(id=="child"){task.projectId="sub";task.projectAreaId="root";task.areaArchived=true;}
            if(id=="other")task.projectId="elsewhere";
            if(id=="untagged")task.tagIds={"tag-b"};
            if(id=="open")task.status="OPEN";
            if(id=="cancelled")task.status="CANCELLED";
            if(id=="deleted")task.deletedAtUtc="2026-11-05T01:00:00.000Z";
            tasks.append(task);
        }
        auto select=[&](QString tag,QString category,QString search={}){return QueryService::select(tasks,"completed",today,search,false,tag,0,0,category,{},true,false);};
        QCOMPARE(select({},{}).size(),4);
        QCOMPARE(select("tag-a",{}).size(),3);
        QCOMPARE(select({},"root").size(),3);
        const auto intersection=select("tag-a","root","review");QSet<QString> ids;for(const auto& task:intersection)ids.insert(task.id);
        QCOMPARE(ids,(QSet<QString>{"direct","child"}));
        QCOMPARE(select("tag-a","sub").first().id,QString("child"));
        QVERIFY(select("tag-b","elsewhere").isEmpty());
        QVERIFY(select("tag-a","root","missing").isEmpty());
    }
    void widgetCompletedRangeAndPaging(){
        const QDate today(2026,12,8);QList<Task> items;
        Task open;open.id="open";open.title="open";open.projectId="a";open.projectStatus="OPEN";open.projectPlanning="ACTIVE";open.planningState="ACTIVE";open.startOn=today;items.append(open);
        for(int i=0;i<125;++i){auto done=open;done.id=QString("done-%1").arg(i,3,10,QChar('0'));done.status="COMPLETED";done.completedAtUtc=QString("2026-12-08T%1:00:00.000Z").arg(i%24,2,10,QChar('0'));items.append(done);}
        auto future=items.last();future.id="future";future.startOn=today.addDays(1);items.append(future);
        auto deleted=items.last();deleted.id="deleted";deleted.deletedAtUtc="2026-12-08T00:00:00Z";items.append(deleted);
        auto other=items.last();other.id="other";other.deletedAtUtc.clear();other.projectId="b";items.append(other);
        int total=0;auto page=QueryService::selectWidget(items,"project:a",true,today,true,100,&total);
        QCOMPARE(total,125);QCOMPARE(page.size(),101);QCOMPARE(page.first().id,QString("open"));
        for(qsizetype i=1;i<page.size();++i)QCOMPARE(page[i].status,QString("COMPLETED"));
        QCOMPARE(QueryService::selectWidget(items,"project:a",true,today,true,0,&total).size(),1);QCOMPARE(total,125);
        QCOMPARE(QueryService::selectWidget(items,"project:a",false,today,true,200,&total).size(),127);QCOMPARE(total,126);
        QCOMPARE(QueryService::selectWidget(items,"today",false,today,true,200,&total).size(),1);QCOMPARE(total,0);
        QCOMPARE(QueryService::selectWidget(items,"project:a",false,today).size(),1);
        QVERIFY(QueryService::selectWidget(items,"all",false,today,true,100,&total).isEmpty());QCOMPARE(total,0);
    }
    void widgetCategoryRangeUsesCanonicalOwnershipAndToday()
    {
        const QDate today(2026,11,5);QList<Task> tasks;
        for(int i=0;i<220;++i){
            Task task;task.id=QString::number(i);task.title=task.id;task.planningState=i%4==0?"SOMEDAY":"ACTIVE";
            task.status=i%11==0?"COMPLETED":i%13==0?"CANCELLED":"OPEN";
            task.areaId=i%3==0?"root":"";task.projectId=i%3==1?"child":"";
            task.projectAreaId=task.projectId.isEmpty()?QString():QString("root");task.projectStatus="OPEN";task.projectPlanning="ACTIVE";
            if(i%2)task.startOn=today.addDays(i%7-3);if(i%17==0)task.deletedAtUtc="deleted";
            task.areaArchived=i%19==0;task.projectDeleted=i%23==0;task.syncRemoteDeletionPending=i%29==0;
            if(i%5==0)task.parentTaskId="parent";tasks.append(task);
        }
        const auto original=tasks;
        for(const QString context:{QString("today"),QString("area:root"),QString("project:root"),QString("project:child")})for(const bool todayOnly:{false,true}){
            QSet<QString> expected,actual;
            for(const auto& task:tasks)if(QueryService::inView(task,context,today) && (context=="today" || !todayOnly || QueryService::inView(task,"today",today)))expected.insert(task.id);
            const auto selected=QueryService::selectWidget(tasks,context,todayOnly,today);
            for(const auto& task:selected){QCOMPARE(task.listDepth,0);actual.insert(task.id);}
            QCOMPARE(actual,expected);QCOMPARE(selected.size(),actual.size());
        }
        const auto all=QueryService::selectWidget(tasks,"project:child",false,today);
        QVERIFY(std::any_of(all.cbegin(),all.cend(),[](const Task& task){return task.planningState=="SOMEDAY";}));
        QVERIFY(QueryService::selectWidget(tasks,"all",false,today).isEmpty());
        QVERIFY(QueryService::selectWidget(tasks,"project:",false,today).isEmpty());QCOMPARE(tasks,original);
    }
    void indexedProjectionKeepsGroupingCollapseAndSearchSemantics()
    {
        const QDate today(2026,11,4);Task root;root.id="root";root.title="match root";root.sortOrder=2;
        Task child=root;child.id="child";child.title="match child";child.parentTaskId=root.id;child.sortOrder=1;
        Task detached=child;detached.id="detached";detached.areaId="other";
        Task grandchild=child;grandchild.id="grandchild";grandchild.parentTaskId=child.id;grandchild.sortOrder=3;
        const QList<Task> input{grandchild,child,detached,root};const auto original=input;
        const auto selected=QueryService::select(input,"all",today);QCOMPARE(selected.size(),4);
        int nested=-1;for(int i=0;i<selected.size();++i)if(selected[i].id==root.id)nested=i;
        QVERIFY(nested>=0);QCOMPARE(selected[nested].listChildCount,1);QCOMPARE(selected[nested+1].id,child.id);QCOMPARE(selected[nested+1].listDepth,1);QCOMPARE(selected[nested+2].id,grandchild.id);QCOMPARE(selected[nested+2].listDepth,2);
        const auto collapsed=QueryService::select(input,"all",today,{},false,{},0,0,{}, {root.id});QCOMPARE(collapsed.size(),2);
        const auto searched=QueryService::select(input,"all",today,"match",false,{},0,0,{}, {root.id});QCOMPARE(searched.size(),4);
        auto deleted=input;for(auto& task:deleted){task.deletedAtUtc="deleted";task.deletionGroupId="group";}deleted[1].deletionGroupId="other";
        const auto trash=QueryService::select(deleted,"trash",today);QCOMPARE(trash.size(),4);for(const auto& task:trash)if(task.id==child.id)QCOMPARE(task.listDepth,0);
        QCOMPARE(input,original);
    }
    void purgeScopesAreAtomicAndTerminal() {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath("purge.sqlite")).ok());
        TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);
        const auto parent=service.create("parent secret","anytime").value;
        const auto child=service.createSubtask("child secret",parent.id).value;
        const auto other=service.create("local secret","anytime").value;
        QVERIFY(!service.purge({{parent.id,parent.rowVersion}},true).ok());
        QVERIFY(service.batch({{parent.id,parent.rowVersion},{other.id,other.rowVersion}},"delete").ok());
        QSqlQuery legacyHeading(db.connection());
        QVERIFY(legacyHeading.exec("INSERT INTO projects(id,title,created_at_utc,updated_at_utc) VALUES('11111111-1111-4111-8111-111111111111','synthetic category','2026-10-22T08:00:00.000Z','2026-10-22T08:00:00.000Z')"));
        QVERIFY(legacyHeading.exec("INSERT INTO headings(id,project_id,title,created_at_utc,updated_at_utc) VALUES('22222222-2222-4222-8222-222222222222','11111111-1111-4111-8111-111111111111','synthetic heading','2026-10-22T08:00:00.000Z','2026-10-22T08:00:00.000Z')"));
        legacyHeading.prepare("UPDATE tasks SET project_id='11111111-1111-4111-8111-111111111111',heading_id='22222222-2222-4222-8222-222222222222' WHERE id=? OR id=?");legacyHeading.addBindValue(parent.id);legacyHeading.addBindValue(child.id);QVERIFY(legacyHeading.exec());
        const auto deleted=repo.all().value;
        const auto root=repo.find(parent.id).value;
        QCOMPARE(service.purge({{parent.id,root.rowVersion+1}},true).error.key,QStringLiteral("conflict"));
        QCOMPARE(repo.all().value,deleted);
        QSqlQuery q(db.connection());
        QVERIFY(q.exec(QStringLiteral("CREATE TRIGGER reject_purge BEFORE UPDATE OF purged_at_utc ON tasks WHEN OLD.id='%1' BEGIN SELECT RAISE(ABORT,'injected'); END").arg(child.id)));
        QVERIFY(!service.purge({{parent.id,root.rowVersion}},true).ok());QCOMPARE(repo.all().value,deleted);
        QVERIFY(q.exec("DROP TRIGGER reject_purge"));
        const auto originalOther=repo.find(other.id).value;
        q.prepare("INSERT INTO task_reminder_history(id,task_id,scheduled_at_utc,fired_at_utc) VALUES('purge-history',?,'2026-10-22T08:00:00.000Z','2026-10-22T08:00:00.000Z')");q.addBindValue(other.id);QVERIFY(q.exec());QCOMPARE(repo.reminderHistory().value.size(),1);
        QVERIFY(service.purge({{other.id,originalOther.rowVersion}},false).ok());
        QVERIFY(repo.reminderHistory().value.isEmpty());
        QVERIFY(!repo.find(other.id).ok());const auto hidden=repo.find(other.id,true).value;
        QCOMPARE(hidden.title,originalOther.title);QVERIFY(hidden.purgedAtUtc.isEmpty());QVERIFY(!hidden.localRemovedAtUtc.isEmpty());
        QVERIFY(service.purge({{parent.id,root.rowVersion},{child.id,repo.find(child.id).value.rowVersion}},true).ok());
        QVERIFY(repo.all().value.isEmpty());QCOMPARE(repo.all(true).value.size(),3);
        for(const auto& id:{parent.id,child.id}){const auto tombstone=repo.find(id,true).value;QCOMPARE(tombstone.title,QStringLiteral("[deleted]"));QVERIFY(!tombstone.purgedAtUtc.isEmpty());QVERIFY(tombstone.headingId.isEmpty());QVERIFY(!service.changeState(id,tombstone.rowVersion,"restore").ok());}
        QVERIFY(db.checkIntegrity().ok());
    }
    void batchRestoreIsAtomicAndPreservesOlderDeletions() {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath("batch-restore.sqlite")).ok());
        TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);
        const auto root=service.create("parent","anytime").value;
        const auto child=service.createSubtask("child",root.id).value;
        const auto prior=service.createSubtask("older deletion",root.id).value;
        const auto other=service.create("independent","anytime").value;
        QVERIFY(service.changeState(prior.id,prior.rowVersion,"delete").ok());
        QVERIFY(service.batch({{root.id,root.rowVersion},{other.id,other.rowVersion}},"delete").ok());
        const auto before=repo.all().value;
        QList<QPair<QString,qint64>> selected;
        for(const auto& id:{child.id,root.id,other.id})selected.append({id,repo.find(id).value.rowVersion});
        auto stale=selected;++stale.last().second;
        QCOMPARE(service.batch(stale,"restore").error.key,QStringLiteral("conflict"));QCOMPARE(repo.all().value,before);
        QSqlQuery trigger(db.connection());
        QVERIFY(trigger.exec(QStringLiteral("CREATE TRIGGER reject_restore BEFORE UPDATE OF deleted_at_utc ON tasks WHEN OLD.id='%1' AND NEW.deleted_at_utc IS NULL BEGIN SELECT RAISE(ABORT,'injected restore failure'); END").arg(other.id)));
        QVERIFY(!service.batch(selected,"restore").ok());QCOMPARE(repo.all().value,before);
        QVERIFY(trigger.exec("DROP TRIGGER reject_restore"));QVERIFY(service.batch(selected,"restore").ok());
        for(const auto& id:{root.id,child.id,other.id})QVERIFY(repo.find(id).value.deletedAtUtc.isEmpty());
        QCOMPARE(repo.find(child.id).value.parentTaskId,root.id);
        QVERIFY(!repo.find(prior.id).value.deletedAtUtc.isEmpty());
        QVERIFY(!service.batch({{other.id,repo.find(other.id).value.rowVersion}},"restore").ok());
    }
    void batchDeleteDeduplicatesTreesAndRollsBackBeforeUndo() {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath("batch-delete.sqlite")).ok());
        TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);
        const auto root=service.create("parent","anytime").value;
        const auto child=service.createSubtask("child",root.id).value;
        const auto prior=service.createSubtask("previously deleted",root.id).value;
        const auto other=service.create("other","anytime").value;
        QVERIFY(service.changeState(prior.id,prior.rowVersion,"delete").ok());
        const auto oldDeletion=repo.find(prior.id).value;
        QList<QPair<QString,qint64>> selection{{child.id,repo.find(child.id).value.rowVersion},{root.id,repo.find(root.id).value.rowVersion},{other.id,repo.find(other.id).value.rowVersion}};
        const auto before=repo.all().value;
        auto stale=selection;++stale.last().second;
        QVERIFY(!service.batch(stale,"delete").ok());QCOMPARE(repo.all().value,before);
        QSqlQuery trigger(db.connection());
        QVERIFY(trigger.exec(QStringLiteral("CREATE TRIGGER reject_batch_delete BEFORE UPDATE OF deleted_at_utc ON tasks WHEN OLD.id='%1' AND NEW.deleted_at_utc IS NOT NULL BEGIN SELECT RAISE(ABORT,'injected delete failure'); END").arg(other.id)));
        QVERIFY(!service.batch(selection,"delete").ok());QCOMPARE(repo.all().value,before);
        QVERIFY(trigger.exec("DROP TRIGGER reject_batch_delete"));
        QVERIFY(service.batch(selection,"delete").ok());
        QCOMPARE(repo.find(child.id).value.rowVersion,child.rowVersion+1);
        QCOMPARE(repo.find(child.id).value.deletionGroupId,repo.find(root.id).value.deletionGroupId);
        QCOMPARE(repo.find(prior.id).value.deletionGroupId,oldDeletion.deletionGroupId);
        QList<QPair<QString,qint64>> restore;
        for(const auto& id:{root.id,child.id,other.id}){const auto task=repo.find(id).value;QVERIFY(!task.deletedAtUtc.isEmpty());restore.append({id,task.rowVersion});}
        QVERIFY(service.batch(restore,"restore").ok());
        for(const auto& id:{root.id,child.id,other.id})QVERIFY(repo.find(id).value.deletedAtUtc.isEmpty());
        QCOMPARE(repo.find(prior.id).value.deletedAtUtc,oldDeletion.deletedAtUtc);
    }
    void batchReopenPreservesGroupsAndRollsBackWholeSelection() {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath("batch-reopen.sqlite")).ok());
        TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);
        const auto root=service.create("parent","anytime");QVERIFY(root.ok());
        const auto child=service.createSubtask("same completion",root.value.id);QVERIFY(child.ok());
        const auto prior=service.createSubtask("previously completed",root.value.id);QVERIFY(prior.ok());
        const auto other=service.create("other","anytime");QVERIFY(other.ok());
        QVERIFY(service.changeState(prior.value.id,prior.value.rowVersion,"complete").ok());
        QVERIFY(service.changeState(root.value.id,repo.find(root.value.id).value.rowVersion,"complete").ok());
        QVERIFY(service.changeState(other.value.id,other.value.rowVersion,"complete").ok());
        const auto before=repo.all().value;
        QList<QPair<QString,qint64>> selection{{root.value.id,repo.find(root.value.id).value.rowVersion},{other.value.id,repo.find(other.value.id).value.rowVersion},{child.value.id,repo.find(child.value.id).value.rowVersion}};
        auto stale=selection;--stale.last().second;
        QCOMPARE(service.batch(stale,"reopen",{}).error.key,QStringLiteral("conflict"));QCOMPARE(repo.all().value,before);
        QSqlQuery trigger(db.connection());
        QVERIFY(trigger.exec(QStringLiteral("CREATE TRIGGER reject_batch_reopen BEFORE UPDATE OF status ON tasks WHEN OLD.id='%1' AND NEW.status='OPEN' BEGIN SELECT RAISE(ABORT,'injected reopen failure'); END").arg(other.value.id)));
        QVERIFY(!service.batch(selection,"reopen",{}).ok());QCOMPARE(repo.all().value,before);
        QVERIFY(trigger.exec("DROP TRIGGER reject_batch_reopen"));
        QVERIFY(service.batch(selection,"reopen",{}).ok());
        for(const auto& id:{root.value.id,child.value.id,other.value.id})QCOMPARE(repo.find(id).value.status,QStringLiteral("OPEN"));
        QCOMPARE(repo.find(prior.value.id).value.status,QStringLiteral("COMPLETED"));
    }
    void twoLevelRelationsRejectNewDepthWithoutMutatingData() {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath("two-level.sqlite")).ok());TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);
        const auto root=service.create("root","anytime");QVERIFY(root.ok());const auto child=service.createSubtask("child",root.value.id);QVERIFY(child.ok());const auto other=service.create("other","anytime");QVERIFY(other.ok());const auto before=repo.all().value;
        QCOMPARE(service.createSubtask("grandchild",child.value.id).error.key,QStringLiteral("taskParentDepth"));QCOMPARE(repo.all().value,before);
        TaskPatch patch;patch.parentTaskId=FieldPatch<QString>::set(child.value.id);QCOMPARE(service.edit(other.value.id,other.value.rowVersion,patch).error.key,QStringLiteral("taskParentDepth"));QCOMPARE(repo.all().value,before);QVERIFY(repo.editHistory(other.value.id).value.isEmpty());
        patch.parentTaskId=FieldPatch<QString>::set(other.value.id);QCOMPARE(service.edit(root.value.id,root.value.rowVersion,patch).error.key,QStringLiteral("taskHasChildren"));QCOMPARE(repo.all().value,before);QVERIFY(repo.editHistory(root.value.id).value.isEmpty());
        patch.parentTaskId=FieldPatch<QString>::clear();const auto detached=service.edit(child.value.id,child.value.rowVersion,patch);QVERIFY(detached.ok());QVERIFY(detached.value.parentTaskId.isEmpty());
        patch.parentTaskId=FieldPatch<QString>::set(other.value.id);const auto moved=service.edit(child.value.id,detached.value.rowVersion,patch);QVERIFY(moved.ok());QCOMPARE(moved.value.parentTaskId,other.value.id);
        const auto legacy=legacyChild(repo,service,child.value.id);QVERIFY(legacy.ok());patch={};patch.title=FieldPatch<QString>::set("legacy still editable");QVERIFY(service.edit(legacy.value.id,legacy.value.rowVersion,patch).ok());
        QCOMPARE(service.createSubtask("deeper",legacy.value.id).error.key,QStringLiteral("taskParentDepth"));
    }

    void smartListsMatchExactlyAndOrdinaryListsKeepHierarchy() {
        const QDate today(2026,10,22);Task parent;parent.id="parent";parent.title="parent";parent.planningState="ACTIVE";parent.startOn=today;parent.important=true;
        Task child;child.id="child";child.title="child";child.parentTaskId=parent.id;child.planningState="ACTIVE";
        Task scheduled=child;scheduled.id="scheduled";scheduled.startOn=today.addDays(4);Task done=child;done.id="done";done.status="COMPLETED";Task deleted=child;deleted.id="deleted";deleted.deletedAtUtc="2026-10-22T08:00:00Z";
        const QList<Task> tasks{parent,child,scheduled,done,deleted};
        QCOMPARE(QueryService::select(tasks,"today",today,{},false,{},0,0,{}, {},true,false).size(),1);
        QCOMPARE(QueryService::select(tasks,"scheduled",today,{},false,{},0,0,{}, {},true,false).size(),2);
        QCOMPARE(QueryService::select(tasks,"important",today).size(),1);QCOMPARE(QueryService::select(tasks,"completed",today).size(),1);QCOMPARE(QueryService::select(tasks,"trash",today).size(),1);
        const auto tree=QueryService::select(tasks,"all",today);QCOMPARE(tree.size(),3);QCOMPARE(tree.first().id,parent.id);QCOMPARE(tree[1].listDepth,1);QCOMPARE(tree[2].listDepth,1);
        QCOMPARE(QueryService::select(tasks,"all",today,{},false,{},0,0,{}, {parent.id}).size(),1);
        auto datedChild=child;datedChild.startOn=today;const auto flat=QueryService::select({parent,datedChild},"today",today,{},false,{},0,0,{}, {parent.id},true,false);QCOMPARE(flat.size(),2);QCOMPARE(flat[1].listDepth,0);
        Task timed=child;TaskSchedule schedule;schedule.allDay=false;schedule.startUtc=QDateTime(today,QTime(14,0),QTimeZone::LocalTime);schedule.endUtc=schedule.startUtc.addSecs(3600);timed.schedule=schedule;QCOMPARE(QueryService::plannedDate(timed),today);QCOMPARE(QueryService::todayPeriod(timed,today),2);
        QCOMPARE(QueryService::todayPeriod(timed,today.addDays(1)),0);
    }
    void treeActionsPreserveEarlierCompletionAndDeletionAcrossRestart() {
        QTemporaryDir dir;const auto path=dir.filePath("tree.sqlite");FixedClock clock;QString rootId,childId,nestedId,priorId,deletedId;
        {SqliteDatabase db;QVERIFY(db.open(path).ok());TaskRepository repo(db.connection());TaskService service(repo,clock);
            auto root=service.create("root","anytime");QVERIFY(root.ok());rootId=root.value.id;auto child=service.createSubtask("child",rootId);QVERIFY(child.ok());childId=child.value.id;auto nested=legacyChild(repo,service,childId);QVERIFY(nested.ok());nestedId=nested.value.id;
            auto prior=service.createSubtask("prior",rootId);QVERIFY(prior.ok());priorId=prior.value.id;QVERIFY(service.changeState(priorId,prior.value.rowVersion,"complete").ok());auto deleted=service.createSubtask("deleted",rootId);QVERIFY(deleted.ok());deletedId=deleted.value.id;QVERIFY(service.changeState(deletedId,deleted.value.rowVersion,"delete").ok());
            const auto before=repo.find(rootId).value;const auto completed=service.changeState(rootId,before.rowVersion,"complete");QVERIFY(completed.ok());for(const auto& id:{rootId,childId,nestedId}){const auto task=repo.find(id).value;QCOMPARE(task.status,QStringLiteral("COMPLETED"));QCOMPARE(task.completionGroupId,completed.value.completionGroupId);}QVERIFY(!completed.value.completionGroupId.isEmpty());
            const auto noOp=service.changeState(rootId,completed.value.rowVersion,"complete");QVERIFY(noOp.ok());QCOMPARE(noOp.value.rowVersion,completed.value.rowVersion);
            QVERIFY(service.changeState(rootId,completed.value.rowVersion,"reopen").ok());for(const auto& id:{rootId,childId,nestedId})QCOMPARE(repo.find(id).value.status,QStringLiteral("OPEN"));QCOMPARE(repo.find(priorId).value.status,QStringLiteral("COMPLETED"));
            const auto removed=service.changeState(rootId,repo.find(rootId).value.rowVersion,"delete");QVERIFY(removed.ok());for(const auto& id:{rootId,childId,nestedId,priorId})QCOMPARE(repo.find(id).value.deletionGroupId,removed.value.deletionGroupId);QVERIFY(repo.find(deletedId).value.deletionGroupId!=removed.value.deletionGroupId);
            TaskPatch patch;patch.title=FieldPatch<QString>::set("forbidden");QVERIFY(!service.edit(childId,repo.find(childId).value.rowVersion,patch).ok());}
        SqliteDatabase db;QVERIFY(db.open(path).ok());TaskRepository repo(db.connection());TaskService service(repo,clock);const auto root=repo.find(rootId).value;QVERIFY(service.changeState(rootId,root.rowVersion,"restore").ok());for(const auto& id:{rootId,childId,nestedId,priorId})QVERIFY(repo.find(id).value.deletedAtUtc.isEmpty());QCOMPARE(repo.find(childId).value.parentTaskId,rootId);QCOMPARE(repo.find(nestedId).value.parentTaskId,childId);QVERIFY(!repo.find(deletedId).value.deletedAtUtc.isEmpty());
    }
    void failedTreeCommandsRollBackEveryTaskAndHistory() {
        for(const auto& action:QStringList{"complete","delete","move"}){QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath("rollback.sqlite")).ok());TaskRepository repo(db.connection());FixedClock clock;CatalogRepository catalog(db.connection());CatalogService catalogs(catalog,clock);TaskService service(repo,clock,&catalogs);CatalogItem category;category.kind="project";category.title="target";const auto target=catalogs.save(category);QVERIFY(target.ok());
            const auto root=service.create("root","anytime");QVERIFY(root.ok());const auto child=service.createSubtask("child",root.value.id);QVERIFY(child.ok());const auto nested=legacyChild(repo,service,child.value.id);QVERIFY(nested.ok());const auto before=repo.all().value;
            QSqlQuery q(db.connection());QVERIFY(q.exec(QStringLiteral("CREATE TRIGGER fail_tree BEFORE UPDATE ON tasks WHEN OLD.id='%1' BEGIN SELECT RAISE(ABORT,'injected'); END").arg(nested.value.id)));
            if(action=="move"){TaskPatch patch;patch.projectId=FieldPatch<QString>::set(target.value.id);QVERIFY(!service.edit(root.value.id,root.value.rowVersion,patch).ok());}else QVERIFY(!service.changeState(root.value.id,root.value.rowVersion,action).ok());QCOMPARE(repo.all().value,before);for(const auto& task:before)QCOMPARE(repo.editHistory(task.id).value.size(),task.id==nested.value.id ? 1 : 0);
            QVERIFY(q.exec("DROP TRIGGER fail_tree"));QCOMPARE(service.changeState(root.value.id,root.value.rowVersion+1,"delete").error.code,ErrorCode::Conflict);QCOMPARE(repo.all().value,before);
        }
    }
    void movingAChildExtractsItsWholeBranchAndBatchHandlesOverlap() {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath("move.sqlite")).ok());FixedClock clock;TaskRepository repo(db.connection());CatalogRepository catalog(db.connection());CatalogService catalogs(catalog,clock);TaskService service(repo,clock,&catalogs);CatalogItem category;category.kind="project";category.title="target";const auto target=catalogs.save(category);QVERIFY(target.ok());
        const auto root=service.create("root","anytime");const auto child=service.createSubtask("child",root.value.id);const auto nested=legacyChild(repo,service,child.value.id);TaskPatch patch;patch.projectId=FieldPatch<QString>::set(target.value.id);const auto moved=service.edit(root.value.id,root.value.rowVersion,patch);QVERIFY(moved.ok());for(const auto& id:{root.value.id,child.value.id,nested.value.id})QCOMPARE(repo.find(id).value.projectId,target.value.id);QCOMPARE(repo.find(child.value.id).value.parentTaskId,root.value.id);
        patch={};patch.projectId=FieldPatch<QString>::clear();const auto extracted=service.edit(child.value.id,repo.find(child.value.id).value.rowVersion,patch);QVERIFY(extracted.ok());QVERIFY(extracted.value.parentTaskId.isEmpty());QVERIFY(repo.find(nested.value.id).value.projectId.isEmpty());QCOMPARE(repo.find(nested.value.id).value.parentTaskId,child.value.id);QCOMPARE(repo.find(root.value.id).value.projectId,target.value.id);
        const auto c=repo.find(child.value.id).value,n=repo.find(nested.value.id).value;QVERIFY(service.batch({{n.id,n.rowVersion},{c.id,c.rowVersion}},"complete").ok());QCOMPARE(repo.find(c.id).value.completionGroupId,repo.find(n.id).value.completionGroupId);QVERIFY(service.changeState(c.id,repo.find(c.id).value.rowVersion,"reopen").ok());QCOMPARE(repo.find(n.id).value.status,QStringLiteral("OPEN"));QVERIFY(!service.batch({{c.id,c.rowVersion},{n.id,n.rowVersion}},"complete").ok());
        patch={};patch.parentTaskId=FieldPatch<QString>::set(root.value.id);QCOMPARE(service.edit(c.id,repo.find(c.id).value.rowVersion,patch).error.key,QStringLiteral("taskHasChildren"));
        // Explicitly promote the old descendant before reattaching both leaves.
        patch.parentTaskId=FieldPatch<QString>::clear();QVERIFY(service.edit(n.id,repo.find(n.id).value.rowVersion,patch).ok());patch.parentTaskId=FieldPatch<QString>::set(root.value.id);QVERIFY(service.edit(n.id,repo.find(n.id).value.rowVersion,patch).ok());QVERIFY(service.edit(c.id,repo.find(c.id).value.rowVersion,patch).ok());for(const auto& id:{c.id,n.id})QCOMPARE(repo.find(id).value.projectId,target.value.id);
    }
    void parentCyclesAndIndependentPinsRemainProtected() {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath("tree-attributes.sqlite")).ok());TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);const auto parent=service.create("parent","anytime");QVERIFY(parent.ok());const auto child=service.createSubtask("child",parent.value.id);QVERIFY(child.ok());const auto nested=legacyChild(repo,service,child.value.id);QVERIFY(nested.ok());const auto before=repo.find(parent.value.id).value;
        TaskPatch patch;patch.parentTaskId=FieldPatch<QString>::set(nested.value.id);QCOMPARE(service.edit(parent.value.id,parent.value.rowVersion,patch).error.key,QStringLiteral("taskParentCycle"));QCOMPARE(repo.find(parent.value.id).value,before);patch.parentTaskId=FieldPatch<QString>::set(parent.value.id);QCOMPARE(service.edit(parent.value.id,parent.value.rowVersion,patch).error.key,QStringLiteral("taskParentCycle"));QCOMPARE(repo.find(parent.value.id).value,before);
        patch={};patch.pinned=FieldPatch<bool>::set(true);patch.important=FieldPatch<bool>::set(true);const auto pinned=service.edit(child.value.id,child.value.rowVersion,patch);QVERIFY(pinned.ok());QVERIFY(pinned.value.pinned && pinned.value.important);QVERIFY(!pinned.value.todayFocus);QVERIFY(!repo.find(parent.value.id).value.pinned && !repo.find(parent.value.id).value.important);
        const auto tree=QueryService::select(repo.all().value,"all",clock.localToday());QCOMPARE(tree.size(),3);QCOMPARE(tree[0].id,parent.value.id);QCOMPARE(tree[1].id,child.value.id);QCOMPARE(tree[1].listDepth,1);QCOMPARE(tree[2].listDepth,2);const auto priority=QueryService::select(repo.all().value,"important",clock.localToday());QCOMPARE(priority.size(),1);QCOMPARE(priority.first().id,child.value.id);QCOMPARE(priority.first().listDepth,0);
        patch={};patch.parentTaskId=FieldPatch<QString>::clear();const auto detached=service.edit(child.value.id,pinned.value.rowVersion,patch);QVERIFY(detached.ok());QVERIFY(detached.value.parentTaskId.isEmpty());QVERIFY(detached.value.pinned && detached.value.important);QCOMPARE(repo.find(nested.value.id).value.parentTaskId,child.value.id);QCOMPARE(repo.editHistory(child.value.id).value.size(),2);QVERIFY(!service.edit(child.value.id,pinned.value.rowVersion,patch).ok());QCOMPARE(repo.editHistory(child.value.id).value.size(),2);
    }
    void navigationDoesNotPretendPausedProjectsAreActionable() {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath(QStringLiteral("paused-navigation.sqlite"))).ok());
        FixedClock clock;CatalogRepository catalog(db.connection());CatalogService catalogs(catalog,clock);TaskRepository repo(db.connection());TaskService service(repo,clock,&catalogs);
        CatalogItem project;project.kind=QStringLiteral("project");project.title=QStringLiteral("paused");project.planningState=QStringLiteral("SOMEDAY");
        const auto saved=catalogs.save(project);QVERIFY(saved.ok());const auto created=service.create(QStringLiteral("keep me"),QStringLiteral("project:")+saved.value.id);QVERIFY(created.ok());
        for(const auto& view:{QStringLiteral("today"),QStringLiteral("anytime"),QStringLiteral("upcoming")}){
            const auto moved=service.moveToView(created.value.id,created.value.rowVersion,view,QDate(2026,10,25));QVERIFY(!moved.ok());QCOMPARE(moved.error.key,QStringLiteral("destinationUnavailable"));QCOMPARE(repo.find(created.value.id).value,created.value);
        }
    }
    void navigationMovesPreserveContentAndRejectConflicts() {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath(QStringLiteral("navigation.sqlite"))).ok());
        TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);
        auto task=service.create(QStringLiteral("moving"),QStringLiteral("date:2026-10-26")).value;
        TaskPatch patch;patch.deadlineOn=FieldPatch<QDate>::set(QDate(2026,10,30));patch.notes=FieldPatch<QString>::set(QStringLiteral("keep notes"));
        patch.remindAtUtc=FieldPatch<QString>::set(QStringLiteral("2026-10-25T09:00:00.000Z"));
        task=service.edit(task.id,task.rowVersion,patch).value;
        const auto before=task;
        QVERIFY(!service.moveToView(task.id,task.rowVersion,QStringLiteral("upcoming"),QDate(2026,11,1)).ok());QCOMPARE(repo.find(task.id).value,before);
        QVERIFY(!service.moveToView(task.id,task.rowVersion,QStringLiteral("upcoming"),clock.localToday()).ok());QCOMPARE(repo.find(task.id).value,before);
        auto moved=service.moveToView(task.id,task.rowVersion,QStringLiteral("today"));QVERIFY(moved.ok());task=moved.value;
        QCOMPARE(task.startOn,std::optional<QDate>(clock.localToday()));QCOMPARE(task.deadlineOn,before.deadlineOn);QVERIFY(task.todayFocus);
        QVERIFY(!service.moveToView(task.id,before.rowVersion,QStringLiteral("inbox")).ok());QCOMPARE(repo.find(task.id).value,task);
        moved=service.moveToView(task.id,task.rowVersion,QStringLiteral("someday"));QVERIFY(moved.ok());task=moved.value;
        QVERIFY(QueryService::inView(task,QStringLiteral("someday"),clock.localToday()));QVERIFY(!task.todayFocus);QCOMPARE(task.deadlineOn,before.deadlineOn);
        moved=service.moveToView(task.id,task.rowVersion,QStringLiteral("anytime"));QVERIFY(moved.ok());task=moved.value;
        QVERIFY(QueryService::inView(task,QStringLiteral("anytime"),clock.localToday()));QCOMPARE(task.startOn,std::optional<QDate>(clock.localToday()));
        moved=service.moveToView(task.id,task.rowVersion,QStringLiteral("inbox"));QVERIFY(moved.ok());task=moved.value;
        QVERIFY(QueryService::inView(task,QStringLiteral("inbox"),clock.localToday()));QCOMPARE(task.startOn,std::optional<QDate>(clock.localToday()));QCOMPARE(task.deadlineOn,before.deadlineOn);QVERIFY(task.projectId.isEmpty());QVERIFY(task.areaId.isEmpty());QVERIFY(!task.evening);
        QCOMPARE(task.notes,before.notes);QCOMPARE(task.remindAtUtc,before.remindAtUtc);
        moved=service.moveToView(task.id,task.rowVersion,QStringLiteral("upcoming"),QDate(2026,10,28));QVERIFY(moved.ok());task=moved.value;
        QVERIFY(QueryService::inView(task,QStringLiteral("upcoming"),clock.localToday()));
        moved=service.moveToView(task.id,task.rowVersion,QStringLiteral("anytime"));QVERIFY(moved.ok());task=moved.value;QVERIFY(!task.startOn);
        QVERIFY(!service.moveToView(task.id,task.rowVersion,QStringLiteral("unsupported")).ok());QCOMPARE(repo.find(task.id).value,task);
        moved=service.moveToView(task.id,task.rowVersion,QStringLiteral("logbook"));QVERIFY(moved.ok());QCOMPARE(moved.value.status,QStringLiteral("COMPLETED"));
        QVERIFY(!service.moveToView(task.id,moved.value.rowVersion,QStringLiteral("inbox")).ok());
    }
    void batchRollsBackConflictsAndLateDatabaseFailure()
    {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath(QStringLiteral("batch.sqlite"))).ok());
        TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);
        const auto a=service.create(QStringLiteral("first"),QStringLiteral("anytime")).value;
        const auto b=service.create(QStringLiteral("second"),QStringLiteral("anytime")).value;
        QVERIFY(!service.batch({{a.id,1},{b.id,99}},QStringLiteral("complete")).ok());
        QCOMPARE(repo.find(a.id).value,a);QCOMPARE(repo.find(b.id).value,b);
        QSqlQuery trigger(db.connection());
        QVERIFY(trigger.exec(QStringLiteral("CREATE TRIGGER fail_second BEFORE UPDATE ON tasks WHEN OLD.title='second' BEGIN SELECT RAISE(ABORT,'injected'); END")));
        QVERIFY(!service.batch({{a.id,1},{b.id,1}},QStringLiteral("complete")).ok());
        QCOMPARE(repo.find(a.id).value,a);QCOMPARE(repo.find(b.id).value,b);
        QVERIFY(trigger.exec(QStringLiteral("DROP TRIGGER fail_second")));
        TaskPatch patch;patch.startOn=FieldPatch<QDate>::set(QDate(2026,10,23));
        QVERIFY(service.batch({{a.id,1},{b.id,1}},QStringLiteral("edit"),patch).ok());
        QCOMPARE(repo.find(a.id).value.startOn,std::optional<QDate>(QDate(2026,10,23)));
        QVERIFY(service.batch({{a.id,2},{b.id,2}},QStringLiteral("complete")).ok());
        QCOMPARE(QueryService::select(repo.all().value,QStringLiteral("logbook"),clock.localToday()).size(),2);
        QVERIFY(!service.batch({},QStringLiteral("complete")).ok());
    }
    void notesSearchAndHistoryWindow()
    {
        Task t;t.id=QStringLiteral("a");t.title=QStringLiteral("parent");t.notes=QStringLiteral("中英AbC");
        QCOMPARE(QueryService::select({t},QStringLiteral("inbox"),QDate(2026,10,22),QStringLiteral("abc")).size(),1);
        t.projectId=QStringLiteral("p");t.projectStatus=QStringLiteral("OPEN");
        QCOMPARE(QueryService::select({t},QStringLiteral("inbox"),QDate(2026,10,22),QStringLiteral("abc"),false,{},0,0,QStringLiteral("p")).size(),1);
        QVERIFY(QueryService::select({t},QStringLiteral("inbox"),QDate(2026,10,22),QStringLiteral("abc"),false,{},0,0,QStringLiteral("other")).isEmpty());
        t.status=QStringLiteral("COMPLETED");t.completedAtUtc=QStringLiteral("2026-10-01T00:00:00.000Z");
        QVERIFY(QueryService::select({t},QStringLiteral("logbook"),QDate(2026,10,22),{},false,{},0,7).isEmpty());
        QCOMPARE(QueryService::select({t},QStringLiteral("logbook"),QDate(2026,10,22),{},false,{},0,30).size(),1);
    }
    void lifecyclePersistsAndBacksUpWal()
    {
        QTemporaryDir dir; QVERIFY(dir.isValid());
        const auto path=dir.filePath(QStringLiteral("tasks.sqlite"));
        QString deletedId;
        {
            SqliteDatabase db; QVERIFY(db.open(path).ok());
            {
                QSqlQuery wal(db.connection());
                QVERIFY(wal.exec(QStringLiteral("PRAGMA wal_autocheckpoint=0")));
                QVERIFY(wal.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE)")));
            }
            TaskRepository repo(db.connection()); FixedClock clock; TaskService service(repo,clock);
            QVERIFY(!service.create(QStringLiteral("   ")).ok());
            for(int i=0;i<20;++i) QVERIFY(service.create(QStringLiteral("中文 task %1").arg(i)).ok());
            QCOMPARE(repo.all().value.size(),20);
            auto task=repo.all().value.first();
            auto completed=service.changeState(task.id,task.rowVersion,QStringLiteral("complete"));
            QVERIFY(completed.ok()); QCOMPARE(completed.value.status,QStringLiteral("COMPLETED"));
            QVERIFY(!completed.value.completedAtUtc.isEmpty());
            auto reopened=service.changeState(task.id,completed.value.rowVersion,QStringLiteral("reopen"));
            QVERIFY(reopened.ok()); QVERIFY(reopened.value.completedAtUtc.isEmpty());
            auto cancelled=service.changeState(task.id,reopened.value.rowVersion,QStringLiteral("cancel"));
            QVERIFY(cancelled.ok());QCOMPARE(cancelled.value.status,QStringLiteral("CANCELLED"));QVERIFY(!cancelled.value.cancelledAtUtc.isEmpty());
            auto activeAgain=service.changeState(task.id,cancelled.value.rowVersion,QStringLiteral("reopen"));
            QVERIFY(activeAgain.ok());QVERIFY(activeAgain.value.cancelledAtUtc.isEmpty());
            auto deleted=service.changeState(task.id,activeAgain.value.rowVersion,QStringLiteral("delete"));
            QVERIFY(deleted.ok()); deletedId=task.id;
            QCOMPARE(repo.all().value.size(),20); // Soft deletion retains the row.
            QCOMPARE(QueryService::select(repo.all().value,QStringLiteral("inbox"),clock.localToday()).size(),19);
            QVERIFY(QFileInfo(path+QStringLiteral("-wal")).size()>0);
            auto snapshot=db.createSnapshot(dir.filePath(QStringLiteral("backups"))); QVERIFY(snapshot.ok());
            SqliteDatabase backup; QVERIFY(backup.open(snapshot.value).ok());
            TaskRepository copied(backup.connection()); QCOMPARE(copied.all().value,repo.all().value);
        }
        SqliteDatabase reopened; QVERIFY(reopened.open(path).ok());
        TaskRepository repo(reopened.connection()); FixedClock clock; TaskService service(repo,clock);
        QCOMPARE(repo.all().value.size(),20);
        auto deleted=repo.find(deletedId); QVERIFY(!deleted.value.deletedAtUtc.isEmpty());
        QVERIFY(service.changeState(deletedId,deleted.value.rowVersion,QStringLiteral("restore")).ok());
        QCOMPARE(QueryService::select(repo.all().value,QStringLiteral("inbox"),clock.localToday()).size(),20);
    }

    void validationPatchAndConflictAreAtomic()
    {
        QTemporaryDir dir; SqliteDatabase db; QVERIFY(db.open(dir.filePath(QStringLiteral("tasks.sqlite"))).ok());
        TaskRepository repo(db.connection()); FixedClock clock; TaskService service(repo,clock);
        const auto emoji=QString::fromUcs4(U"😀");
        QVERIFY(service.create(emoji.repeated(512)).ok());
        QVERIFY(!service.create(emoji.repeated(513)).ok());
        auto task=service.create(QStringLiteral("  Date task  ")).value;
        QCOMPARE(task.title,QStringLiteral("Date task"));
        TaskPatch patch;
        patch.startOn=FieldPatch<QDate>::set(QDate(2026,10,24));
        patch.deadlineOn=FieldPatch<QDate>::set(QDate(2026,10,23));
        QVERIFY(!service.edit(task.id,task.rowVersion,patch).ok());
        QCOMPARE(repo.find(task.id).value,task);
        patch.deadlineOn=FieldPatch<QDate>::set(QDate(2026,10,25));
        auto updated=service.edit(task.id,task.rowVersion,patch); QVERIFY(updated.ok());
        QCOMPARE(updated.value.planningState,QStringLiteral("ACTIVE"));
        QCOMPARE(service.edit(task.id,task.rowVersion,patch).error.code,ErrorCode::Conflict);
        TaskPatch clear; clear.startOn=FieldPatch<QDate>::clear();
        auto cleared=service.edit(task.id,updated.value.rowVersion,clear); QVERIFY(cleared.ok());
        QVERIFY(!cleared.value.startOn); QVERIFY(cleared.value.deadlineOn.has_value());
        TaskPatch invalid; invalid.startOn=FieldPatch<QDate>::set(QDate(2026,2,30));
        QVERIFY(!service.edit(task.id,cleared.value.rowVersion,invalid).ok());
        QCOMPARE(repo.find(task.id).value,cleared.value);
        QSqlQuery query(db.connection()); QVERIFY(query.exec(QStringLiteral("PRAGMA query_only=ON")));
        const auto count=repo.all().value.size();
        QVERIFY(!service.create(QStringLiteral("must not persist")).ok());
        QCOMPARE(repo.all().value.size(),count);
    }

    void focusAndSomedayKeepDistinctDateSemantics()
    {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath(QStringLiteral("tasks.sqlite"))).ok());
        TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);
        auto task=service.create(QStringLiteral("plan"),QStringLiteral("upcoming"));QVERIFY(task.ok());
        QCOMPARE(*task.value.startOn,clock.localToday().addDays(1));
        TaskPatch someday; someday.planningState=FieldPatch<QString>::set(QStringLiteral("SOMEDAY"));
        someday.todayFocus=FieldPatch<bool>::set(true);
        auto paused=service.edit(task.value.id,task.value.rowVersion,someday);QVERIFY(paused.ok());
        QCOMPARE(paused.value.startOn,task.value.startOn); // Paused dates must not be rewritten.
        QVERIFY(!QueryService::inView(paused.value,QStringLiteral("today"),clock.localToday()));
        TaskPatch activate;activate.planningState=FieldPatch<QString>::set(QStringLiteral("ACTIVE"));
        activate.notes=FieldPatch<QString>::set(QString());
        auto today=service.edit(task.value.id,paused.value.rowVersion,activate);QVERIFY(today.ok());
        QCOMPARE(*today.value.startOn,clock.localToday());QVERIFY(today.value.notes.isEmpty());
        QCOMPARE(QueryService::select({paused.value},QStringLiteral("inbox"),clock.localToday(),QStringLiteral("PLAN")).size(),1);
        auto completed=service.changeState(task.value.id,today.value.rowVersion,QStringLiteral("complete"));QVERIFY(completed.ok());
        auto duplicate=service.changeState(task.value.id,completed.value.rowVersion,QStringLiteral("complete"));
        QVERIFY(duplicate.ok());QCOMPARE(duplicate.value.rowVersion,completed.value.rowVersion);
        QFile blocked(dir.filePath(QStringLiteral("blocked")));QVERIFY(blocked.open(QIODevice::WriteOnly));blocked.close();
        QVERIFY(!db.createSnapshot(blocked.fileName()+QStringLiteral("/backups")).ok());
        QCOMPARE(repo.find(task.value.id).value,completed.value);
    }

    void repositoryJoinsProjectVisibility()
    {
        QTemporaryDir dir;SqliteDatabase db;QVERIFY(db.open(dir.filePath(QStringLiteral("tasks.sqlite"))).ok());
        TaskRepository repo(db.connection());FixedClock clock;TaskService service(repo,clock);
        const auto task=service.create(QStringLiteral("project task"),QStringLiteral("today"));QVERIFY(task.ok());
        QSqlQuery sql(db.connection());
        QVERIFY(sql.exec(QStringLiteral("INSERT INTO projects(id,title,created_at_utc,updated_at_utc) VALUES('p','test','2026-10-22T00:00:00Z','2026-10-22T00:00:00Z')")));
        sql.prepare(QStringLiteral("UPDATE tasks SET project_id='p' WHERE id=?"));sql.addBindValue(task.value.id);QVERIFY(sql.exec());
        QVERIFY(QueryService::inView(repo.find(task.value.id).value,QStringLiteral("today"),clock.localToday()));
        QVERIFY(sql.exec(QStringLiteral("UPDATE projects SET planning_state='SOMEDAY' WHERE id='p'")));
        QVERIFY(!QueryService::inView(repo.find(task.value.id).value,QStringLiteral("today"),clock.localToday()));
        QVERIFY(QueryService::inView(repo.find(task.value.id).value,QStringLiteral("someday"),clock.localToday()));
        QVERIFY(sql.exec(QStringLiteral("UPDATE projects SET planning_state='ACTIVE',status='COMPLETED' WHERE id='p'")));
        QVERIFY(!QueryService::inView(repo.find(task.value.id).value,QStringLiteral("today"),clock.localToday()));
        QVERIFY(sql.exec(QStringLiteral("UPDATE projects SET status='OPEN' WHERE id='p'")));
        QVERIFY(QueryService::inView(repo.find(task.value.id).value,QStringLiteral("today"),clock.localToday()));
    }

    void unifiedViewsHonorDatesAndProjectState()
    {
        const QDate today(2026,10,22);
        Task task; task.planningState=QStringLiteral("ACTIVE"); task.title=QStringLiteral("中文 Review");
        QVERIFY(QueryService::inView(task,QStringLiteral("anytime"),today));
        QVERIFY(!QueryService::inView(task,QStringLiteral("today"),today));
        task.deadlineOn=today.addDays(1);
        QVERIFY(QueryService::inView(task,QStringLiteral("anytime"),today));
        QVERIFY(!QueryService::inView(task,QStringLiteral("upcoming"),today));
        task.startOn=today.addDays(1);
        QVERIFY(QueryService::inView(task,QStringLiteral("upcoming"),today));
        QVERIFY(!QueryService::inView(task,QStringLiteral("anytime"),today));
        QVERIFY(QueryService::inView(task,QStringLiteral("today"),today.addDays(1)));
        task.startOn=today.addDays(-1);
        QVERIFY(QueryService::inView(task,QStringLiteral("today"),today));
        QVERIFY(QueryService::inView(task,QStringLiteral("anytime"),today));
        task.planningState=QStringLiteral("SOMEDAY");
        QVERIFY(!QueryService::inView(task,QStringLiteral("today"),today));
        QVERIFY(QueryService::inView(task,QStringLiteral("someday"),today));
        task.planningState=QStringLiteral("INBOX");
        QVERIFY(QueryService::inView(task,QStringLiteral("inbox"),today));
        QVERIFY(!QueryService::inView(task,QStringLiteral("today"),today));
        task.planningState=QStringLiteral("ACTIVE"); task.projectId=QStringLiteral("project");
        task.projectPlanning=QStringLiteral("SOMEDAY"); task.projectStatus=QStringLiteral("OPEN");
        QVERIFY(QueryService::inView(task,QStringLiteral("someday"),today));
        QVERIFY(!QueryService::inView(task,QStringLiteral("today"),today));
        task.projectPlanning=QStringLiteral("ACTIVE"); task.projectStatus=QStringLiteral("COMPLETED");
        QVERIFY(!QueryService::inView(task,QStringLiteral("today"),today));
        task.projectStatus=QStringLiteral("OPEN");
        QVERIFY(QueryService::inView(task,QStringLiteral("today"),today));
        QCOMPARE(QueryService::select({task},QStringLiteral("today"),today,QStringLiteral("review")).size(),1);
        task.status=QStringLiteral("COMPLETED");
        QVERIFY(QueryService::inView(task,QStringLiteral("logbook"),today));
        QVERIFY(!QueryService::inView(task,QStringLiteral("today"),today));
    }

    void unknownAndFutureSchemasAreNotOverwritten()
    {
        QTemporaryDir dir; const auto path=dir.filePath(QStringLiteral("tasks.sqlite"));
        {
            SqliteDatabase db; QVERIFY(db.open(path).ok());
            TaskRepository repo(db.connection()); FixedClock clock; TaskService service(repo,clock);
            QVERIFY(service.create(QStringLiteral("retained")).ok());
            QSqlQuery query(db.connection()); QVERIFY(query.exec(QStringLiteral("PRAGMA user_version=999")));
        }
        SqliteDatabase future; QCOMPARE(future.open(path).error.key,QStringLiteral("schemaTooNew"));
        auto raw=future.connection(); QVERIFY(raw.open());
        QSqlQuery query(raw); QVERIFY(query.exec(QStringLiteral("SELECT count(*) FROM tasks"))); QVERIFY(query.next()); QCOMPARE(query.value(0).toInt(),1); query.finish();
        QVERIFY(query.exec(QStringLiteral("PRAGMA user_version=0"))); query.finish(); raw.close();
        SqliteDatabase unknown; QCOMPARE(unknown.open(path).error.key,QStringLiteral("unknownSchema"));
    }
};

QTEST_GUILESS_MAIN(TaskServiceTest)
#include "TaskServiceTest.moc"
