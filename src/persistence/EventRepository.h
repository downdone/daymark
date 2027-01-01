#pragma once
#include "domain/CalendarEvent.h"
#include <QSqlDatabase>
#include <QVariantList>
#include <functional>
namespace daymark {
class TaskRepository;
class RecurrenceRepository;
class EventRepository final {
public:
    explicit EventRepository(QSqlDatabase db):m_db(std::move(db)){}
    Result<QList<CalendarEvent>> all() const;
    using Write = std::function<Result<void>(TaskRepository&, RecurrenceRepository&)>;
    Result<void> transact(const Write& write);
    Result<QVariantList> notifications() const;
    Result<QVariantList> claimTaskReminders(const QString& now);
private:
    QSqlDatabase m_db;
};
}
