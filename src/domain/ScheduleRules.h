#pragma once
#include "CalendarEvent.h"

namespace daymark::ScheduleRules {
CalendarEvent projection(const Task& scheduledTask);
Result<void> validate(const CalendarEvent& event);
QDateTime nextAfter(const QDateTime& anchor,const QString& frequency,int interval,
                    const QTimeZone& zone,const QDateTime& now);
}
