#include "domain/ScheduleRules.h"
#include "TaskService.h"
#include "RecurrenceService.h"
#include "EventService.h"
#include <QSet>
#include <algorithm>
namespace daymark {
CalendarEvent EventService::projection(const Task& task)
{
    return ScheduleRules::projection(task);
}
QString EventService::occurrenceKey(const CalendarEvent& e)
{return e.allDay?e.startOn.toString(Qt::ISODate):e.startUtc.toUTC().toString(Qt::ISODateWithMs);}
Result<void> EventService::validate(const CalendarEvent& event)
{
    return ScheduleRules::validate(event);
}
Result<QDateTime> EventService::localInstant(const QString& input,const QString& zoneId)
{
    const auto format=input.size()==23?QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz"):input.size()==19?QStringLiteral("yyyy-MM-dd HH:mm:ss"):QStringLiteral("yyyy-MM-dd HH:mm");
    const auto parsed=QDateTime::fromString(input,format);const QTimeZone zone(zoneId.toUtf8());
    if(!zone.isValid() || !parsed.isValid() || parsed.toString(format)!=input)return Result<QDateTime>::failure(ErrorCode::ValidationError,QStringLiteral("eventTime"));
    const QDateTime result(parsed.date(),parsed.time(),zone,QDateTime::TransitionResolution::Reject);
    if(!result.isValid())return Result<QDateTime>::failure(ErrorCode::ValidationError,QStringLiteral("eventTime"));return {result.toUTC(),{}};
}
bool EventService::onDate(const CalendarEvent& e,const QDate& date,const QTimeZone& zone)
{
    if(!date.isValid())return false;
    if(!e.materialized && e.repeatFrequency!=QStringLiteral("NONE"))return !visibleDates(e,date,date,zone).isEmpty();
    if(e.allDay)return e.startOn<=date && date<e.endOn;
    const auto start=date.startOfDay(zone),end=date.addDays(1).startOfDay(zone);
    return start.isValid() && end.isValid() && e.startUtc<end && e.endUtc>start;
}
QList<QDate> EventService::visibleDates(const CalendarEvent& e,const QDate& from,const QDate& through,const QTimeZone& zone)
{
    if(!e.materialized && e.repeatFrequency!=QStringLiteral("NONE")) {
        QSet<QDate> merged;for(const auto& instance:occurrences(e,from,through,zone))for(const auto& date:visibleDates(instance,from,through,zone))merged.insert(date);
        auto dates=merged.values();std::sort(dates.begin(),dates.end());return dates;
    }
    const auto first=e.allDay?e.startOn:e.startUtc.toTimeZone(zone).date();
    const auto last=e.allDay?e.endOn.addDays(-1):e.endUtc.addMSecs(-1).toTimeZone(zone).date();
    QList<QDate> dates;
    if(!first.isValid() || !last.isValid() || !from.isValid() || !through.isValid())return dates;
    const auto end=qMin(last,through);
    for(auto date=qMax(first,from);date<=end;date=date.addDays(1))if(e.allDay || onDate(e,date,zone))dates.append(date);
    return dates;
}
QList<CalendarEvent> EventService::occurrences(const CalendarEvent& e,const QDate& from,const QDate& through,const QTimeZone& displayZone)
{
    if(!from.isValid() || !through.isValid() || through<from)return {};
    if(e.materialized){auto instance=e;instance.repeatFrequency=QStringLiteral("NONE");return {instance};}
    if(e.repeatFrequency==QStringLiteral("NONE"))return {e};
    if(!validate(e).ok())return {};
    const QTimeZone zone=e.allDay?displayZone:QTimeZone(e.timeZone.toUtf8());
    const auto start=e.startUtc.toTimeZone(zone),end=e.endUtc.toTimeZone(zone);
    const QDate anchor=e.allDay?e.startOn:start.date();
    const int duration=anchor.daysTo(e.allDay?e.endOn:end.date());
    QList<CalendarEvent> result;
    for(auto date=qMax(anchor,from.addDays(-duration-2));date<=through.addDays(2);date=date.addDays(1)) {
        if(e.repeatUntil.isValid() && date>e.repeatUntil)break;
        const auto days=anchor.daysTo(date);const int months=(date.year()-anchor.year())*12+date.month()-anchor.month();
        bool match=e.repeatFrequency=="DAILY"?days%e.repeatInterval==0:e.repeatFrequency=="WEEKLY"?days%(7*e.repeatInterval)==0:e.repeatFrequency=="MONTHLY"?months%e.repeatInterval==0 && date.day()==anchor.day():(date.year()-anchor.year())%e.repeatInterval==0 && date.month()==anchor.month() && date.day()==anchor.day();
        if(!match)continue;
        auto instance=e;instance.repeatFrequency=QStringLiteral("NONE");
        if(e.allDay){instance.startOn=date;instance.endOn=date.addDays(duration);}
        else {const QDateTime localStart(date,start.time(),zone,QDateTime::TransitionResolution::Reject),localEnd(date.addDays(duration),end.time(),zone,QDateTime::TransitionResolution::Reject);if(!localStart.isValid() || !localEnd.isValid() || localEnd<=localStart)continue;instance.startUtc=localStart.toUTC();instance.endUtc=localEnd.toUTC();}
        if(!visibleDates(instance,from,through,displayZone).isEmpty())result.append(instance);
    }
    return result;
}
Result<QVariantList> EventService::notifications() const
{return m_repository.notifications();}
Result<QVariantList> EventService::claimReminders()
{
    return m_repository.claimTaskReminders(m_clock.nowUtc().toUTC().toString(Qt::ISODateWithMs));
}
namespace {
// Pin every step of a calendar command to the same instant.
class CommandClock final : public IClock {
public:
    explicit CommandClock(QDateTime now):at(std::move(now)){}
    QDate localToday() const override { return at.toLocalTime().date(); }
    QDateTime nowUtc() const override { return at; }
private:
    const QDateTime at;
};

TaskPatch calendarPatch(const CalendarEvent& event,const Task& task)
{
    TaskPatch patch;patch.title=FieldPatch<QString>::set(event.title);patch.notes=FieldPatch<QString>::set(event.notes);patch.links=FieldPatch<QList<TaskLink>>::set(event.links);
    patch.calendarSeries=true;
    TaskSchedule s;s.allDay=event.allDay;s.startOn=event.startOn;s.endOn=event.endOn;s.startUtc=event.startUtc;s.endUtc=event.endUtc;s.timeZone=event.timeZone;s.alertMinutes=event.alertMinutes;patch.schedule=FieldPatch<TaskSchedule>::set(s);
    const auto anchor=s.allDay?s.startOn:s.startUtc.toTimeZone(QTimeZone(s.timeZone.toUtf8())).date();patch.startOn=FieldPatch<QDate>::set(anchor);
    if(event.repeatFrequency!=QStringLiteral("NONE")){
        RecurrenceRule r;r.frequency=event.repeatFrequency;r.interval=event.repeatInterval;r.end=event.repeatUntil;r.anchor=anchor;r.weekdays=1<<(anchor.dayOfWeek()-1);r.monthDay=anchor.day();r.yearMonth=anchor.month();if(task.repeat)r.rowVersion=task.repeat->rowVersion;
        patch.repeat=FieldPatch<RecurrenceRule>::set(r);
    }else if(task.repeat && task.repeat->active)patch.repeat=FieldPatch<RecurrenceRule>::clear();
    return patch;
}
}

Result<void> EventService::save(CalendarEvent event)
{
    event.title=event.title.trimmed();
    const auto valid=validate(event);
    if(!valid.ok())return valid;
    CommandClock clock(m_clock.nowUtc());
    return m_repository.transact([&](TaskRepository& tasks,RecurrenceRepository& rules)->Result<void>{
        TaskService service(tasks,clock);
        const bool creating=event.id.isEmpty();
        const auto task=creating?service.create(event.title,QStringLiteral("anytime")):tasks.find(event.id);
        if(!task.ok())return {task.error};
        if(!creating && task.value.rowVersion!=event.rowVersion)
            return Result<void>::failure(ErrorCode::Conflict,QStringLiteral("eventConflict"));
        const auto saved=service.edit(task.value.id,task.value.rowVersion,calendarPatch(event,task.value));
        if(!saved.ok())return {saved.error};
        const auto generated=RecurrenceService(rules,tasks,clock).generate({},{},{},true);
        return {generated.error};
    });
}

Result<void> EventService::setDeleted(const QString& id,qint64 version,bool deleted)
{
    CommandClock clock(m_clock.nowUtc());
    return m_repository.transact([&](TaskRepository& tasks,RecurrenceRepository&)->Result<void>{
        const auto action=deleted?QStringLiteral("delete"):QStringLiteral("restore");
        return {TaskService(tasks,clock).changeState(id,version,action).error};
    });
}
}
