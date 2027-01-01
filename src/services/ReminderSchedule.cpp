#include "domain/ScheduleRules.h"
#include "ReminderSchedule.h"
#include "TaskService.h"
#include <algorithm>
namespace daymark {
QDateTime ReminderSchedule::nextPending(const QList<Task>& tasks)
{
    QDateTime earliest;
    for(const auto& task:tasks){
        if(!QueryService::reminderEligible(task) || task.remindAtUtc.isEmpty())continue;
        if(!task.reminderFiredAtUtc.isEmpty() && task.reminderRepeat==QStringLiteral("NONE"))continue;
        const auto at=QDateTime::fromString(task.remindAtUtc,Qt::ISODateWithMs);
        if(at.isValid() && (!earliest.isValid() || at<earliest))earliest=at;
    }
    return earliest;
}
QDateTime ReminderSchedule::nextAfter(const QDateTime& anchor,const QString& frequency,int interval,const QTimeZone& zone,const QDateTime& now)
{
    return ScheduleRules::nextAfter(anchor,frequency,interval,zone,now);
}
}
