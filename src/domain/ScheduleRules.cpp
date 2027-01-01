#include "ScheduleRules.h"
#include <QSet>

namespace daymark::ScheduleRules {
CalendarEvent projection(const Task& task)
{
    const auto& s=*task.schedule;CalendarEvent e;e.id=task.id;e.title=task.title;e.notes=task.notes;e.rowVersion=task.rowVersion;e.materialized=true;e.allDay=s.allDay;e.startOn=s.startOn;e.endOn=s.endOn;e.startUtc=s.startUtc;e.endUtc=s.endUtc;e.timeZone=s.timeZone;e.alertMinutes=s.alertMinutes;e.links=task.links;
    if(task.repeat && task.repeat->active){e.repeatFrequency=task.repeat->frequency;e.repeatInterval=task.repeat->interval;e.repeatUntil=task.repeat->end;}return e;
}

Result<void> validate(const CalendarEvent& e)
{
    auto invalid=[](const QString& key){return Result<void>::failure(ErrorCode::ValidationError,key);};
    if(e.title.trimmed().isEmpty() || e.title.toUcs4().size()>512)return invalid(QStringLiteral("titleInvalid"));
    if(e.rowVersion<1)return invalid(QStringLiteral("eventInvalid"));
    if(e.allDay) {
        if(!e.startOn.isValid() || !e.endOn.isValid() || e.endOn<=e.startOn || e.startUtc.isValid() || e.endUtc.isValid() || !e.timeZone.isEmpty())return invalid(QStringLiteral("eventRange"));
    } else if(e.startOn.isValid() || e.endOn.isValid() || !e.startUtc.isValid() || !e.endUtc.isValid() || e.endUtc<=e.startUtc || !QTimeZone(e.timeZone.toUtf8()).isValid())return invalid(QStringLiteral("eventRange"));
    const QStringList frequencies={"NONE","DAILY","WEEKLY","MONTHLY","YEARLY"};
    const auto anchor=e.allDay?e.startOn:e.startUtc.toTimeZone(QTimeZone(e.timeZone.toUtf8())).date();
    const int duration=e.allDay?e.startOn.daysTo(e.endOn):int(e.startUtc.secsTo(e.endUtc)/86400);
    if(!frequencies.contains(e.repeatFrequency) || e.repeatInterval<1 || e.repeatInterval>365 || !QList<int>{-1,0,5,15,30,60,1440}.contains(e.alertMinutes) || (e.repeatUntil.isValid() && e.repeatUntil<anchor) || (e.repeatFrequency!="NONE" && duration>366))return invalid(QStringLiteral("eventSeriesInvalid"));
    QSet<QString> ids;
    for(const auto& link:e.links) {
        if(link.taskId.isEmpty() || ids.contains(link.taskId) || (link.role!=QStringLiteral("preparation") && link.role!=QStringLiteral("followup")))return invalid(QStringLiteral("eventInvalid"));
        ids.insert(link.taskId);
    }
    return {};
}
QDateTime nextAfter(const QDateTime& anchor,const QString& frequency,int interval,const QTimeZone& zone,const QDateTime& now)
{
    if(!anchor.isValid() || !now.isValid() || !zone.isValid() || interval<1 || frequency==QStringLiteral("NONE"))return {};
    const auto local=anchor.toTimeZone(zone);const auto date=local.date(),through=now.toTimeZone(zone).date();qint64 index=1;
    if(frequency==QStringLiteral("DAILY"))index=qMax<qint64>(1,date.daysTo(through)/interval);
    else if(frequency==QStringLiteral("WEEKLY"))index=qMax<qint64>(1,date.daysTo(through)/(qint64(interval)*7));
    else if(frequency==QStringLiteral("MONTHLY"))index=qMax<qint64>(1,((through.year()-date.year())*12+through.month()-date.month())/interval);
    else if(frequency==QStringLiteral("YEARLY"))index=qMax<qint64>(1,(through.year()-date.year())/interval);
    else return {};
    // Gregorian month/day validity repeats within 400 years; bound impossible schedules.
    for(int tries=0;tries<4801;++tries,++index){QDate next;
        if(frequency==QStringLiteral("DAILY"))next=date.addDays(index*interval);
        else if(frequency==QStringLiteral("WEEKLY"))next=date.addDays(index*interval*7);
        else if(frequency==QStringLiteral("MONTHLY")){const auto month=QDate(date.year(),date.month(),1).addMonths(index*interval);if(!month.isValid() || month.year()>9999)return {};next=QDate(month.year(),month.month(),date.day());}
        else {const auto year=qint64(date.year())+index*interval;if(year>9999)return {};next=QDate(int(year),date.month(),date.day());}
        if(!next.isValid())continue;if(next.year()>9999)return {};
        const QDateTime candidate(next,local.time(),zone,QDateTime::TransitionResolution::Reject);if(candidate.isValid() && candidate>now)return candidate.toUTC();
    }return {};
}
}
