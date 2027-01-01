#pragma once
#include "persistence/SqliteDatabase.h"
#include "persistence/DataTransfer.h"
#include "services/TaskService.h"
#include "services/RecurrenceService.h"
#include "services/TaskCycleService.h"
#include <QObject>
#include <QJsonObject>
#include <memory>
#include <functional>

namespace daymark {
// A snapshot crosses the worker boundary only as values. Never publish a
// mixture of fresh tasks, old catalog entries and another profile's reminders.
struct WorkspaceSnapshot {
    QList<Task> tasks;
    QList<CatalogItem> catalog;
    QList<RecurrenceRule> rules;
    QVariantList notifications;
    QVariantList candidates;
};

// Created without a DB connection; connection creation and destruction occur on the worker thread.
class TaskWorker final : public QObject {
public:
    SqliteDatabase database;
    std::unique_ptr<TaskRepository> repository;
    std::unique_ptr<TaskService> service;
    std::unique_ptr<CatalogRepository> catalog;
    std::unique_ptr<CatalogService> catalogService;
    std::unique_ptr<RecurrenceRepository> recurrence;
    std::unique_ptr<RecurrenceService> recurrenceService;
    std::unique_ptr<TaskCycleRepository> cycles;
    std::unique_ptr<TaskCycleService> cycleService;
    std::optional<ImportPlan> pendingImport;
    quint64 profileGeneration=0,pendingImportGeneration=0;
    SystemClock clock;
    Result<QJsonObject> profile() const;
    template<class T> Result<T> mutate(const std::function<Result<T>()>& command);
    // The DB worker serializes commands. A negative probe ends this tick
    // without running any write command. A positive probe uses normal journaling.
    Result<bool> maintenanceDue(bool includeReminders) const
    {
        const auto now=clock.nowUtc();
        const auto due=cycles->due(now,1);
        if(!due.ok())return {false,due.error};
        if(!due.value.isEmpty())return {true,{}};
        return includeReminders?repository->mayHaveDueReminder(now):Result<bool>{false,{}};
    }
    Result<WorkspaceSnapshot> snapshot() const
    {
        const auto tasks=repository->all();
        if(!tasks.ok())return {{},tasks.error};
        const auto entries=catalog->all();
        if(!entries.ok())return {{},entries.error};
        const auto rules=recurrence->all();
        if(!rules.ok())return {{},rules.error};
        const auto history=repository->reminderHistory();
        if(!history.ok())return {{},history.error};
        const auto candidates=repository->reminderCandidates();
        if(!candidates.ok())return {{},candidates.error};
        return {{tasks.value,entries.value,rules.value,history.value,candidates.value},{}};
    }
    Result<WorkspaceSnapshot> load(const QString& path)
    {
        ++profileGeneration;pendingImport.reset();
        recurrenceService.reset();recurrence.reset();service.reset();cycleService.reset();cycles.reset();repository.reset();catalogService.reset();catalog.reset();
        const auto opened=database.open(path);
        if(!opened.ok()) return {{},opened.error};
        repository=std::make_unique<TaskRepository>(database.connection());
        catalog=std::make_unique<CatalogRepository>(database.connection());
        catalogService=std::make_unique<CatalogService>(*catalog,clock);
        cycles=std::make_unique<TaskCycleRepository>(database.connection());
        cycleService=std::make_unique<TaskCycleService>(*cycles,*repository,clock);
        service=std::make_unique<TaskService>(*repository,clock,catalogService.get(),cycleService.get());
        recurrence=std::make_unique<RecurrenceRepository>(database.connection());
        recurrenceService=std::make_unique<RecurrenceService>(*recurrence,*repository,clock);
        const auto due=maintenanceDue(false);
        if(!due.ok())return {{},due.error};
        if(due.value){
            const auto advanced=mutate<int>([&]{return cycleService->advance();});
            if(!advanced.ok())return {{},advanced.error};
        }
        return snapshot();
    }
};

}
