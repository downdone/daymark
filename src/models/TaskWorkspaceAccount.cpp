#include "TaskWorkspace.h"
#include "TaskWorker_p.h"
#include "sync/Journal.h"
#include "telemetry/Telemetry.h"
#include <QSettings>
#include <QFileInfo>
#include <QDir>
#include <QUrl>

namespace daymark {
Result<QJsonObject> TaskWorker::profile() const
{
    return sync::Journal(database.connection()).profile();
}

// All three command shapes use the same savepoint and outbox boundary.
template<class T> Result<T> TaskWorker::mutate(const std::function<Result<T>()>& command)
{
    const auto db=database.connection();
    ScopedTransaction tx(db);
    if(!tx.active())return Result<T>::failure(ErrorCode::PersistenceError,QStringLiteral("databaseWrite"));
    sync::Journal journal(db);
    const auto current=journal.profile();
    if(!current.ok())return Result<T>::failure(current.error.code,current.error.key);
    const bool account=current.value.value("mode")==QStringLiteral("ACCOUNT");
    sync::Mapping mapping(db);
    auto before=account?mapping.journalFrame():Result<sync::Mapping::JournalFrame>{};
    if(!before.ok())return Result<T>::failure(before.error.code,before.error.key);
    auto result=command();
    if(!result.ok())return result;
    if(account){
        auto after=mapping.journalFrame();
        if(!after.ok())return Result<T>::failure(after.error.code,after.error.key);
        auto graphs=mapping.journalGraphs(std::move(before.value),std::move(after.value));
        if(!graphs.ok())return Result<T>::failure(graphs.error.code,graphs.error.key);
        const auto recorded=journal.record(graphs.value.first,graphs.value.second);
        if(!recorded.ok())return Result<T>::failure(recorded.error.code,recorded.error.key);
    }
    if(!tx.commit())return Result<T>::failure(ErrorCode::PersistenceError,QStringLiteral("databaseWrite"));
    return result;
}
template Result<int> TaskWorker::mutate<int>(const std::function<Result<int>()>&);
template Result<void> TaskWorker::mutate<void>(const std::function<Result<void>()>&);
template Result<Task> TaskWorker::mutate<Task>(const std::function<Result<Task>()>&);

void TaskWorkspace::switchSyncDatabase(const QString& path,std::function<void(Result<void>)> completed)
{
    if(!m_ready || !begin()){completed(Result<void>::failure(ErrorCode::Cancelled,QStringLiteral("syncWorkspaceBusy")));return;}
    ++m_importGeneration;
    m_importSummary.clear();
    m_ready=false;
    m_taskNotifications.clear();
    invalidateProjectionProfile();
    const auto previous=m_path;refreshReminderAlerts();m_undoTimer.stop();m_lastDeleted.clear();m_lastBatchDeleted.clear();m_collapsedTasks.clear();m_eventUndoId.clear();m_view=QStringLiteral("inbox");m_scope=m_view;m_search.clear();m_tagFilter.clear();m_projectFilter.clear();
    QPointer<TaskWorkspace> self(this);auto* worker=m_worker;
    QMetaObject::invokeMethod(worker,[self,worker,path,previous,completed=std::move(completed)]{
        auto loaded=worker->load(path);
        const auto loadError=loaded.error;
        if(!loaded.ok())loaded=worker->load(previous);
        if(self)QMetaObject::invokeMethod(self.data(),[self,path,previous,loaded,loadError,completed]{
            if(!self)return;
            self->m_busy=false;
            self->m_ready=loaded.ok();
            self->m_path=loadError.code==ErrorCode::None?path:previous;
            self->loadReminderPresentation();
            self->loadWidgetBrowsePreferences();
            if(self->m_ready){
                self->installSnapshot(loaded.value);
                self->publishCommittedSnapshot(QStringLiteral("restore"));
            }
            self->m_error=loaded.ok()?loadError:loaded.error;
            const auto error=self->m_error;
            emit self->stateChanged();
            completed(Result<void>{error});
            if(self && self->m_ready)self->maintain();
        },Qt::QueuedConnection);
    },Qt::QueuedConnection);
}
void TaskWorkspace::telemetryExecute(const QString& binding,const QString& operation,const QJsonObject& input,std::function<void(Result<QJsonObject>)> completed)
{
    if(!m_ready){completed(Result<QJsonObject>::failure(ErrorCode::Cancelled,QStringLiteral("syncWorkspaceNotReady")));return;}
    const auto generation=m_profileGeneration;
    const auto file=telemetry::Queue::path(m_path,binding);QPointer<TaskWorkspace> self(this);
    QMetaObject::invokeMethod(m_worker,[self,file,binding,operation,input,generation,completed=std::move(completed)]{
        const auto result=telemetry::Queue::execute(file,binding,operation,input);
        if(self)QMetaObject::invokeMethod(self.data(),[self,result,generation,completed]{
            if(!self)return;
            if(generation!=self->m_profileGeneration){
                completed(Result<QJsonObject>::failure(ErrorCode::Cancelled,QStringLiteral("syncStaleCallback")));
                return;
            }
            completed(result);
        },Qt::QueuedConnection);
    },Qt::QueuedConnection);
}
void TaskWorkspace::syncExecute(const QString& operation,const QJsonObject& input,std::function<void(Result<QJsonObject>)> completed)
{
    if((operation==QStringLiteral("batch") || operation==QStringLiteral("snapshot")) && m_syncApplyPaused){
        if(input.contains(QStringLiteral("generation")) && m_syncState.contains(QStringLiteral("generation")) && input.value(QStringLiteral("generation")).toVariant()!=m_syncState.value(QStringLiteral("generation"))){completed(Result<QJsonObject>::failure(ErrorCode::Cancelled,QStringLiteral("syncStaleCallback")));return;}
        const auto generation=m_profileGeneration;
        QTimer::singleShot(100,this,[this,generation,operation,input,completed=std::move(completed)]()mutable{
            if(generation!=m_profileGeneration){
                completed(Result<QJsonObject>::failure(ErrorCode::Cancelled,QStringLiteral("syncStaleCallback")));
                return;
            }
            syncExecute(operation,input,std::move(completed));
        });
        return;
    }
    if(!m_ready){completed(Result<QJsonObject>::failure(ErrorCode::Cancelled,QStringLiteral("syncWorkspaceNotReady")));return;}
    QPointer<TaskWorkspace> self(this);auto* worker=m_worker;const auto generation=m_profileGeneration;
    QMetaObject::invokeMethod(worker,[self,worker,operation,input,generation,completed=std::move(completed)]{
        Result<QJsonObject> result;
        if(operation==QStringLiteral("bind") && !sync::supportsTaskCycles(input.value("capabilities").toObject())){
            const auto cycleData=worker->cycles->hasAny();
            if(!cycleData.ok())result.error=cycleData.error;
            else if(cycleData.value)result.error={ErrorCode::ValidationError,QStringLiteral("cycleSyncUnsupported")};
        }
        if(result.ok() && (operation==QStringLiteral("bind") || operation==QStringLiteral("reconcile") || operation==QStringLiteral("rebuild"))){
            const auto backup=worker->database.createSnapshot(QFileInfo(worker->database.connection().databaseName()).dir().filePath(QStringLiteral("backups/accounts")));
            if(!backup.ok())result.error=backup.error;
        }
        if(result.ok()){
            ScopedTransaction tx(worker->database.connection());if(!tx.active())result=Result<QJsonObject>::failure(ErrorCode::PersistenceError,QStringLiteral("syncDatabaseWrite"));
            else{result=sync::Journal(worker->database.connection()).execute(operation,input);if(result.ok() && !tx.commit())result=Result<QJsonObject>::failure(ErrorCode::PersistenceError,QStringLiteral("syncDatabaseWrite"));}
        }
        const bool changed=result.ok() && (operation==QStringLiteral("batch") || operation==QStringLiteral("snapshot") || operation==QStringLiteral("resolve"));
        const auto read=changed?worker->snapshot():Result<WorkspaceSnapshot>{};
        if(self)QMetaObject::invokeMethod(self.data(),[self,result,changed,read,generation,completed]{
            if(!self)return;
            if(self->m_profileGeneration!=generation){
                completed(Result<QJsonObject>::failure(ErrorCode::Cancelled,QStringLiteral("syncStaleCallback")));
                return;
            }
            auto final=result;
            if(!read.ok())final.error=read.error;
            else if(changed){
                self->installSnapshot(read.value);
                self->publishCommittedSnapshot(QStringLiteral("sync"));
                emit self->stateChanged();
            }
            completed(final);
        },Qt::QueuedConnection);
    },Qt::QueuedConnection);
}
bool TaskWorkspace::runTransfer(const QString& operation,std::function<Result<QString>(TaskWorker&)> command)
{
    if(!m_ready || !begin())return false;
    const auto importGeneration=m_importGeneration;
    QPointer<TaskWorkspace> self(this);auto* worker=m_worker;
    QMetaObject::invokeMethod(worker,[self,worker,operation,importGeneration,command=std::move(command)]{
        const auto result=command(*worker);
        const bool applied=result.ok() && operation==QStringLiteral("applyImport");
        const auto read=applied?worker->snapshot():Result<WorkspaceSnapshot>{};
        if(self)QMetaObject::invokeMethod(self.data(),[self,result,read,operation,importGeneration,applied]{
            if(!self)return;
            self->m_busy=false;
            if(operation==QStringLiteral("previewImport") && importGeneration!=self->m_importGeneration){emit self->stateChanged();emit self->operationFinished(operation,false);return;}
            self->m_error=result.error;
            if(!read.ok()){
                self->m_error=read.error;
                emit self->stateChanged();emit self->operationFinished(operation,false);return;
            }
            if(applied)self->installSnapshot(read.value);
            if(result.ok() && (operation!=QStringLiteral("previewImport") || importGeneration==self->m_importGeneration)) {
                self->m_info=result.value;
                if(operation==QStringLiteral("previewImport"))self->m_importSummary=result.value;
                if(operation==QStringLiteral("applyImport")){
                    self->m_importSummary.clear();self->m_lastDeleted.clear();self->m_lastBatchDeleted.clear();
                    QSettings settings(QFileInfo(self->m_path).dir().filePath(QStringLiteral("ui.ini")),QSettings::IniFormat);
                    self->m_sundayFirst=settings.value(QStringLiteral("calendar/sundayFirst"),false).toBool();
                    self->m_themeMode=qBound(0,settings.value(QStringLiteral("appearance/themeMode"),0).toInt(),2);
                    self->m_textScale=qBound(1.0,settings.value(QStringLiteral("appearance/textScale"),1.0).toDouble(),2.0);
                }
            }
            const bool success=result.ok();
            if(applied){self->invalidateProjectionProfile();self->publishCommittedSnapshot(QStringLiteral("restore"));emit self->localMutationCommitted();}
            emit self->stateChanged();emit self->operationFinished(operation,success);
        },Qt::QueuedConnection);
    },Qt::QueuedConnection);return true;
}
bool TaskWorkspace::exportData(const QString& input,bool csv)
{
    const QUrl url(input);const auto path=url.isLocalFile()?url.toLocalFile():input;
    return runTransfer(QStringLiteral("export"),[path,csv](TaskWorker& w){DataTransfer transfer(w.database);const auto result=csv?transfer.exportCsv(path):transfer.exportJson(path);return Result<QString>{result.ok()?tr("已导出：%1").arg(QDir::toNativeSeparators(path)):QString(),result.error};});
}
bool TaskWorkspace::previewImport(const QString& input,bool snapshot)
{
    const QUrl url(input);const auto path=url.isLocalFile()?url.toLocalFile():input;
    if(m_busy)return false;
    m_importSummary.clear();
    return runTransfer(QStringLiteral("previewImport"),[path,snapshot](TaskWorker& w){
        w.pendingImport.reset();const auto plan=DataTransfer::preview(path,snapshot);if(!plan.ok())return Result<QString>{{},plan.error};
        w.pendingImport=plan.value;w.pendingImportGeneration=w.profileGeneration;return Result<QString>{tr("校验通过：%1 行数据。预览保留在内存，当前数据库尚未修改。").arg(plan.value.rows),{}};
    });
}
void TaskWorkspace::discardImport()
{
    ++m_importGeneration;
    if(m_info==m_importSummary)m_info.clear();
    m_importSummary.clear();
    QMetaObject::invokeMethod(m_worker,[worker=m_worker]{worker->pendingImport.reset();},Qt::QueuedConnection);
    emit stateChanged();
}
bool TaskWorkspace::applyImport(bool replace)
{
    return runTransfer(QStringLiteral("applyImport"),[replace](TaskWorker& w){
        if(!w.pendingImport || w.pendingImportGeneration!=w.profileGeneration)return Result<QString>::failure(ErrorCode::ValidationError,QStringLiteral("importInvalid"));
        sync::Journal journal(w.database.connection());const auto profile=journal.profile();if(!profile.ok())return Result<QString>{{},profile.error};const bool account=profile.value.value("mode")==QStringLiteral("ACCOUNT");
        if(account && replace)return Result<QString>::failure(ErrorCode::ValidationError,QStringLiteral("syncReplaceSeparateProfile"));
        std::unique_ptr<ScopedTransaction> scope;if(account){scope=std::make_unique<ScopedTransaction>(w.database.connection());if(!scope->active())return Result<QString>::failure(ErrorCode::PersistenceError,QStringLiteral("databaseWrite"));}
        const auto before=account?sync::Mapping(w.database.connection()).capture():Result<sync::Graph>{};if(!before.ok())return Result<QString>{{},before.error};
        auto plan=*w.pendingImport;
        if(account)plan.document.remove(QStringLiteral("settings"));
        DataTransfer transfer(w.database);const auto result=transfer.apply(plan,replace);if(!result.ok())return Result<QString>{{},result.error};
        if(account){const auto after=sync::Mapping(w.database.connection()).capture();if(!after.ok())return Result<QString>{{},after.error};const auto recorded=journal.recordImport(before.value,after.value);if(!recorded.ok())return Result<QString>{{},recorded.error};if(!scope->commit())return Result<QString>::failure(ErrorCode::PersistenceError,QStringLiteral("databaseWrite"));}
        w.pendingImport.reset();return Result<QString>{tr("已导入 %1 行，跳过 %2 行ID冲突。%3%4").arg(result.value.added).arg(result.value.skipped).arg(replace?tr("替换前已创建完整备份。"):QString()).arg(result.value.settingsApplied?QString():tr("数据已提交，但外观设置未能保存；请在设置页重试。")),{}};
    });
}
}
