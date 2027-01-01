#include "TaskWorkspace.h"
#include "services/TaskService.h"
#include "services/EventService.h"
#include "services/ReminderSchedule.h"
#include <utility>

namespace daymark {
void TaskWorkspace::refresh(bool snapshotChanged)
{
    if(snapshotChanged){
    QHash<QString,QString> paths;const auto tree=categoryTree();for(int i=0;i<tree.size();++i)paths.insert(tree[i].toMap().value("id").toString(),QStringLiteral("%1").arg(i+1,8,10,QLatin1Char('0')));for(auto& task:m_cache)task.categoryOrderPath=task.projectId.isEmpty() && task.areaId.isEmpty()?QStringLiteral("00000000"):paths.value(task.projectId.isEmpty()?task.areaId:task.projectId,QStringLiteral("99999999"));
    struct Counts { int total=0, pending=0; };
    QSet<QString> deleted;
    QHash<QString,Counts> children;
    for(const auto& task:std::as_const(m_cache)){
        if(!task.deletedAtUtc.isEmpty())deleted.insert(task.id);
        else if(!task.parentTaskId.isEmpty()){
            auto& counts=children[task.parentTaskId];
            ++counts.total;
            if(task.status==QStringLiteral("OPEN"))++counts.pending;
        }
    }
    m_events.clear();
    for(auto& task:m_cache){
        const auto counts=children.value(task.id);
        task.parentDeleted=deleted.contains(task.parentTaskId);
        task.totalSubtasks=counts.total;
        task.pendingSubtasks=counts.pending;
        if(task.schedule && task.deletedAtUtc.isEmpty())m_events.append(EventService::projection(task));
    }

    m_viewCounts.clear();for(const auto& code:QStringList{QStringLiteral("today"),QStringLiteral("scheduled"),QStringLiteral("all"),QStringLiteral("important"),QStringLiteral("completed"),QStringLiteral("inbox"),QStringLiteral("trash")}){int count=0;for(const auto& task:m_cache)if(QueryService::inView(task,code,m_today))++count;m_viewCounts.insert(code,count);}
    m_taskIndex.clear();m_taskIndex.reserve(m_cache.size());for(qsizetype row=0;row<m_cache.size();++row)m_taskIndex.insert(m_cache[row].id,row);
    m_nextReminder=ReminderSchedule::nextPending(m_cache);
    m_nextCycle={};
    for(const auto& t:m_cache)if(t.cycle && t.cycle->rule.active && t.cycle->nextStartUtc.isValid() &&
                                 t.status==QStringLiteral("COMPLETED") && t.deletedAtUtc.isEmpty() && !t.syncRemoteDeletionPending &&
                                 (!m_nextCycle.isValid() || t.cycle->nextStartUtc<m_nextCycle))m_nextCycle=t.cycle->nextStartUtc;
    }
    const int groupRole=m_view==QStringLiteral("today") ? TaskListModel::Section : m_view==QStringLiteral("upcoming") ? TaskListModel::StartOn : m_view.startsWith(QStringLiteral("project:")) ? TaskListModel::HeadingTitle : m_view==QStringLiteral("scheduled") ? TaskListModel::PlannedDate : m_view==QStringLiteral("completed") ? TaskListModel::CompletionMonth : m_view==QStringLiteral("trash") ? TaskListModel::DeletedAt : (m_view==QStringLiteral("anytime") || m_view==QStringLiteral("all")) ? TaskListModel::ContextGroup : 0;
    m_tasks.replace(QueryService::select(m_cache,m_view,m_today,m_search,m_includeCompleted,m_tagFilter,m_upcomingDays,m_historyDays,m_projectFilter,m_view==QStringLiteral("trash") ? QSet<QString>{} : m_collapsedTasks,(smartView() || !m_search.isEmpty() || m_preferences.value(QStringLiteral("listShowSubtasks")).toBool()),m_view==QStringLiteral("trash") || !smartView()),m_today,groupRole);
    if(snapshotChanged){
        m_todayTasks.replace(QueryService::select(m_cache,QStringLiteral("today"),m_today,{},false,{},0,0,{}, {},true,false),m_today);
        m_deadlineTasks.replace(QueryService::select(m_cache,QStringLiteral("deadlines"),m_today,{},false,{},m_upcomingDays),m_today);
        refreshWidgetBrowse();
    }
    refreshReminderAlerts();
}
void TaskWorkspace::invalidateProjectionProfile()
{
    ++m_profileGeneration;
    m_history.reset();
    emit historyChanged();
    m_committedTaskVersions.clear();m_committedCatalogVersions.clear();m_committedCycleVersions.clear();
    emit profileGenerationChanged();
}
void TaskWorkspace::publishCommittedSnapshot(const QString& source)
{
    refresh();
    QHash<QString,qint64> tasks,catalog,cycles;
    tasks.reserve(m_cache.size());catalog.reserve(m_catalog.size());
    for(const auto& task:m_cache)if(task.deletedAtUtc.isEmpty() && !task.syncRemoteDeletionPending){
        tasks.insert(task.id,task.rowVersion);
        if(task.cycle)cycles.insert(task.id,task.cycle->rowVersion);
    }
    for(const auto& item:m_catalog)catalog.insert(item.kind+QLatin1Char(':')+item.id,item.rowVersion);
    const auto changed=[](const QHash<QString,qint64>& previous,const QHash<QString,qint64>& current){
        QStringList ids;
        for(auto it=current.cbegin();it!=current.cend();++it)if(previous.value(it.key(),-1)!=it.value())ids.append(it.key());
        for(auto it=previous.cbegin();it!=previous.cend();++it)if(!current.contains(it.key()))ids.append(it.key());
        return ids;
    };
    const auto taskIds=changed(m_committedTaskVersions,tasks),catalogIds=changed(m_committedCatalogVersions,catalog);
    const auto cycleIds=changed(m_committedCycleVersions,cycles);
    m_committedTaskVersions=std::move(tasks);m_committedCatalogVersions=std::move(catalog);
    m_committedCycleVersions=std::move(cycles);
    if(taskIds.isEmpty() && catalogIds.isEmpty() && cycleIds.isEmpty())return;
    emit snapshotCommitted({{"profileGeneration",profileGeneration()},{"projectionRevision",QString::number(++m_projectionRevision)},
                            {"source",source},{"changedTaskIds",taskIds},{"changedCatalogIds",catalogIds},{"changedCycleTaskIds",cycleIds}});
}
}
