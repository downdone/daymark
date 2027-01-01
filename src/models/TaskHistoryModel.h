#pragma once
#include <QVariantList>
#include "domain/Task.h"

namespace daymark {
// The workspace exposes only read access. A new selection, even the same ID,
// supersedes outstanding pages. Reset fences requests across profile changes.
class TaskHistoryModel final {
public:
    struct Request {
        QString id;
        quint64 serial;
        qsizetype offset;
    };
    void reset() {
        ++serial;
        selected.clear();
        pending=false;
        edits.clear();
        cycles.clear();
    }
    Request select(const QString& id) {
        reset();
        selected=id;
        pending=true;
        return {id,serial,0};
    }
    bool canLoadMore() const { return !pending && !selected.isEmpty(); }
    Request next() {
        pending=true;
        return {selected,++serial,cycles.size()};
    }
    bool finish(const Request& request,const Result<QVariantList>& history,const Result<QVariantList>& page) {
        if(!pending || request.serial!=serial || request.id!=selected || request.offset!=cycles.size())return false;
        pending=false;
        if(history.ok() && page.ok()){
            if(!history.value.isEmpty())edits=history.value;
            cycles.append(page.value);
        }
        return true;
    }
    bool loading() const {return pending;}
    const QVariantList& editRows() const {return edits;}
    const QVariantList& cycleRows() const {return cycles;}
private:
    quint64 serial=0;
    QString selected;
    bool pending=false;
    QVariantList edits,cycles;
};
}
