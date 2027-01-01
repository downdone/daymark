#include "EventRepository.h"
#include "TaskRepository.h"
#include "RecurrenceRepository.h"
#include "domain/ScheduleRules.h"
#include "ScopedTransaction.h"

namespace daymark {
// Compatibility adapter: CalendarEvent is a projection of a Task, not storage.
Result<QList<CalendarEvent>> EventRepository::all() const
{
    TaskRepository repository(m_db);const auto tasks=repository.all();if(!tasks.ok())return {{},tasks.error};QList<CalendarEvent> result;
    for(const auto& task:tasks.value)if(task.schedule && task.deletedAtUtc.isEmpty()){
        result.append(ScheduleRules::projection(task));
    }
    return {result,{}};
}
Result<QVariantList> EventRepository::notifications() const
{return TaskRepository(m_db).reminderHistory();}
Result<QVariantList> EventRepository::claimTaskReminders(const QString& now)
{
    const auto due=TaskRepository(m_db).claimDueReminders(now);if(!due.ok())return {{},due.error};QVariantList rows;for(const auto& task:due.value)rows.append(QVariantMap{{"taskId",task.id},{"eventId",task.id},{"title",task.title},{"firedAt",now}});return {rows,{}};
}
Result<void> EventRepository::transact(const Write& write)
{
    ScopedTransaction transaction(m_db);
    const auto failure=Result<void>::failure(ErrorCode::PersistenceError,QStringLiteral("databaseWrite"));
    if(!transaction.active())return failure;
    TaskRepository tasks(m_db);
    RecurrenceRepository rules(m_db);
    const auto result=write(tasks,rules);
    if(!result.ok())return transaction.rollback()?result:failure;
    return transaction.commit()?result:failure;
}
}
