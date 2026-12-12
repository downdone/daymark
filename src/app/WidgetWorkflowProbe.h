#pragma once
#include "models/TaskWorkspace.h"
#include "models/WidgetViewModel.h"
#include <QQuickWindow>
#include <QQuickItem>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QInputMethodEvent>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QElapsedTimer>
#include <QImage>
#include <QSet>
#include <QQmlEngine>

namespace daymark {
// Only constructed by the isolated smoke entry, never against a user's database.
class WidgetWorkflowProbe final {
public:
    WidgetWorkflowProbe(TaskWorkspace& workspace,WidgetViewModel& controller,QQuickWindow* main,QQuickWindow* widget,QString shot)
        :w(workspace),c(controller),main(main),widget(widget),shot(std::move(shot)){wait.start();}
    ~WidgetWorkflowProbe(){QObject::disconnect(maintenanceObservation);}
    QString advance(){
        if(finished)return QStringLiteral("DONE");
        if(!w.ready() || w.busy())return {};
        auto fail=[&](const QString& why){return QStringLiteral("Widget workflow %1: %2").arg(phase).arg(why);};
        auto* inspector=find("widgetTaskInspector");auto* inbox=find("widgetReminderInbox");
        if(!inbox || (phase>=2 && !inspector))return fail("missing panels");
        if(phase==0){w.setPreference("systemReminders",false);w.setPreference("reminderPopups",false);c.selectForm(0);c.setVisible(true);w.createTodayTask(QStringLiteral("小窗流程验收"));}
        else if(phase==1){
            id=w.widgetTasks()->taskIdAt(0);if(id.isEmpty())return fail("fixture task");
            if(find("widgetCompletedSection"))return fail("Today must not display a completed group");
            if(c.panelSidebarWidth()==0)return fail("category rail did not expand");
            width=c.panelRect().width();
            if(!QMetaObject::invokeMethod(widget,"openSmallTask",Q_ARG(QVariant,id),Q_ARG(QVariant,QVariant::fromValue(find("widgetMore")))))return fail("open inspector");
        }else if(phase==2){
            if(!inspector->property("visible").toBool())return fail("inspector not visible");
            capturePopup(inspector,"inspector");
            auto* title=find("widgetInspectorTitle");
            if(saveCycle==0){title->setProperty("text",QString());QMetaObject::invokeMethod(inspector,"markDirty");if(!click("widgetInspectorClose"))return fail("failed save pointer");++saveCycle;return {};}
            if(inspector->property("localError").toString().isEmpty() || w.task(id).value("title").toString()!=QStringLiteral("小窗流程验收"))return fail("failed save must retain panel and original task");
            title->setProperty("text",QStringLiteral("就近修改已保存"));QMetaObject::invokeMethod(inspector,"markDirty");
            if(!click("widgetInspectorClose"))return fail("close inspector pointer");
        }else if(phase==3){
            if(inspector->property("visible").toBool() || w.task(id).value("title").toString()!=QStringLiteral("就近修改已保存"))return fail(QStringLiteral("save on close visible=%1 dirty=%2 saving=%3 error=%4 title=%5 workspace=%6").arg(inspector->property("visible").toBool()).arg(inspector->property("dirty").toBool()).arg(inspector->property("saving").toBool()).arg(inspector->property("localError").toString(),w.task(id).value("title").toString(),w.errorText()));
            if(!click("widgetReminders"))return fail("bell pointer");
        }else if(phase==4){
            if(!inbox->property("visible").toBool() || find("reminderInboxList")->property("count").toInt()!=0)return fail("empty inbox");
            QMetaObject::invokeMethod(inbox,"close");
            w.saveDetails(id,w.task(id).value("rowVersion").toLongLong(),{{"remindAtUtc",QDateTime::currentDateTimeUtc().addSecs(1).toString(Qt::ISODateWithMs)}});wait.restart();
        }else if(phase==5){
            if(w.pendingReminderCount()==0){if(wait.elapsed()<6000)return {};return fail("reminder did not arrive");}
            if(auto* automatic=main->findChild<QQuickWindow*>("reminderPopup");automatic && automatic->isVisible())return fail("disabled automatic popup");
            key=w.reminderAlerts().first().toMap().value("key").toString();click("widgetReminders");
        }else if(phase==6){
            if(find("reminderInboxList")->property("count").toInt()!=1)return fail("inbox count");
            capture(widget,"small-window");capturePopup(inbox,"reminders");
            if(!click("reminderInboxSnooze-"+key))return fail("snooze pointer");
        }else if(phase==7){
            if(w.pendingReminderCount()!=0 || !inbox->property("visible").toBool())return fail("snooze keeps panel");
            if(!click("reminderInboxUndo"))return fail("undo pointer");
        }else if(phase==8){
            if(w.pendingReminderCount()!=1)return fail("undo reminder");
            if(!click("reminderInboxClose"))return fail("close pointer");
        }else if(phase==9){
            if(w.pendingReminderCount()!=1 || inbox->property("visible").toBool())return fail("close must not acknowledge");
            QMetaObject::invokeMethod(widget,"openActivityCapture");
        }else if(phase==10){
            auto* source=find("widgetActivitySource");source->setProperty("text",w.dateOffset(3)+QStringLiteral(" 14:00—15:30，在A会议室召开复盘会。")+w.dateOffset(2)+QStringLiteral("前提交材料。"));
            if(!click("widgetActivityConfirm"))return fail("preview pointer");
        }else if(phase==11){
            if(find("widgetActivityCandidates")->property("count").toInt()!=2)return fail("two preview candidates");
            if(editCycle==0){if(!click("widgetCandidateTime-0"))return fail("edit candidate pointer");++editCycle;return {};}
            if(editCycle==1){if(!find("widgetCandidateEditor")->property("visible").toBool())return fail("candidate nearby editor");find("widgetCandidateTitle")->setProperty("text",QStringLiteral("确认后的复盘会议"));if(!click("widgetCandidateApply"))return fail("apply candidate pointer");++editCycle;return {};}
            if(find("widgetCandidateEditor")->property("visible").toBool())return fail("candidate editor did not close");capture(widget,"extraction");if(!click("widgetActivityConfirm"))return fail("confirm pointer");
        }else if(phase==12){
            if(find("widgetActivityCapture")->property("opened").toBool())return fail("create retains erroneous draft");
            w.setView("all");if(w.tasks()->rowCount()!=3 || w.widgetTasks()->rowCount()!=1)return fail("atomic create and future tasks stay out of Today");
            w.setThemeMode(2);w.setTextScale(2);
        }else if(phase==13){
            QVariant result;QMetaObject::invokeMethod(widget,"verifyLayout",Q_RETURN_ARG(QVariant,result));if(result.toString()!="PASS")return fail(result.toString());
            capture(widget,"dark-200");w.setWidgetShowShortcuts(false);
        }else if(phase==14){
            if(c.panelSidebarWidth()!=0 || c.panelRect().width()!=width)return fail("collapse must keep panel width");
            w.setWidgetShowShortcuts(true);w.setPreference("reduceMotion",true);w.setThemeMode(1);w.setTextScale(1);
            if(!w.saveCatalog({{"kind","project"},{"title",QStringLiteral("拖动来源")}}))return fail("source category fixture");
        }else if(phase==15){
            fromCategory=categoryKey(QStringLiteral("拖动来源"));
            if(!w.saveCatalog({{"kind","project"},{"title",QStringLiteral("拖动目标")}}))return fail("target category fixture");
        }else if(phase==16){
            toCategory=categoryKey(QStringLiteral("拖动目标"));
            if(fixtureCount<10){if(!w.saveCatalog({{"kind","project"},{"title",QStringLiteral("滚动分类%1").arg(fixtureCount++)},{"parentId",toCategory.mid(8)}}))return fail("scroll category fixture");return {};}
            if(!w.saveCatalog({{"kind","project"},{"title",QStringLiteral("其他子分类")},{"parentId",toCategory.mid(8)}}))return fail("nested category fixture");
        }else if(phase==17){
            fullCategory=categoryKey(QStringLiteral("其他子分类"));
            const auto favorites=w.widgetShortcuts();for(const auto& value:favorites)w.setWidgetShortcut(value.toMap().value("key").toString(),false);
            w.setWidgetShortcut(toCategory,true);
            if(!w.moveWidgetTaskToCategory(id,w.task(id).value("rowVersion").toLongLong(),fromCategory,w.widgetProfileToken()))return fail("initial category assignment");
            widget->requestActivate();wait.restart();
        }else if(phase==18){
            const bool native=QGuiApplication::platformName()!=QStringLiteral("offscreen");
            if((native && !widget->isActive()) || widget->property("motionInputBlocked").toBool()){
                if(wait.elapsed()<2000)return {};
                return fail("widget did not activate or finish layout before drag");
            }
            widget->grabWindow();
            if(!startDrag("widgetShortcut-"+toCategory))return fail("start category drag");
        }else if(phase==19){
            if(w.task(id).value("projectId").toString()!=fromCategory.mid(8))return fail("hover moved task before release");
            if(!widget->property("taskDragging").toBool())return fail("widget drag gesture did not stay active over category");
            capture(widget,"category-drop-hover");
            for(const auto type:{QEvent::KeyPress,QEvent::KeyRelease}){QKeyEvent event(type,Qt::Key_Escape,Qt::NoModifier);QCoreApplication::sendEvent(widget,&event);}
        }else if(phase==20){
            pointer(QEvent::MouseButtonRelease,dropAt);
            if(widget->property("taskDragging").toBool() || w.task(id).value("projectId").toString()!=fromCategory.mid(8))return fail("Esc must cancel category drop");
            if(!startDrag("widgetShortcut-"+toCategory))return fail("restart favorite drag");
        }else if(phase==21){pointer(QEvent::MouseButtonRelease,dropAt);
        }else if(phase==22){
            if(w.task(id).value("projectId").toString()!=toCategory.mid(8) || w.widgetContext()!="today")return fail("favorite drop commits without browsing");
            if(!startDrag("widgetRailCategories"))return fail("drag to complete category chooser");wait.restart();
        }else if(phase==23){
            if(!widget->property("categoryPickerOpen").toBool()){if(wait.elapsed()<1600)return {};return fail("category hover must open chooser");}
            if(!widget->property("taskDragging").toBool() || w.task(id).value("projectId").toString()!=toCategory.mid(8))return fail("opening chooser preserves source gesture and task");
            auto* choices=qobject_cast<QQuickItem*>(find("widgetCategoryChoices"));auto* target=qobject_cast<QQuickItem*>(find("widgetCategoryChoice-"+fullCategory));
            const auto y=target?target->mapToItem(choices,QPointF(0,target->height()/2)).y():-1;
            if(!target || y<0 || y>=choices->height()){
                if(wait.elapsed()>4000)return fail("complete chooser edge scroll did not reveal nested target");
                dropAt=choices->mapToScene(QPointF(choices->width()/2,choices->height()-4));pointer(QEvent::MouseMove,dropAt);return {};
            }
            dropAt=target->mapToScene(QPointF(target->width()/2,target->height()/2));pointer(QEvent::MouseMove,dropAt);
        }else if(phase==24){capture(widget,"category-drop-chooser");pointer(QEvent::MouseButtonRelease,dropAt);
        }else if(phase==25){
            if(w.task(id).value("projectId").toString()!=fullCategory.mid(8) || widget->property("categoryPickerOpen").toBool() || widget->property("taskDragging").toBool() || w.widgetContext()!="today")return fail("complete chooser drop commits and closes preview");
            w.setThemeMode(2);w.setTextScale(2);
        }else if(phase==26){if(!startDrag("widgetShortcut-"+toCategory))return fail("dark 200 percent drag target");
        }else if(phase==27){capture(widget,"category-drop-dark-200");pointer(QEvent::MouseButtonRelease,dropAt);
        }else if(phase==28){
            if(w.task(id).value("projectId").toString()!=toCategory.mid(8) || w.widgetContext()!="today")return fail("large text drop commit");
            w.setThemeMode(1);w.setTextScale(1);w.setWidgetShowShortcuts(false);
        }else if(phase==29){
            if(widget->property("motionInputBlocked").toBool() || widget->property("categoryRailWidth").toInt()!=0)return {};
            widget->grabWindow();
            if(!startDrag("widgetCategoryButton"))return fail("collapsed rail chooser target");wait.restart();
        }else if(phase==30){
            if(!widget->property("categoryPickerOpen").toBool()){if(wait.elapsed()<1600)return {};return fail("collapsed rail hover opens chooser");}
            for(const auto type:{QEvent::KeyPress,QEvent::KeyRelease}){QKeyEvent event(type,Qt::Key_Escape,Qt::NoModifier);QCoreApplication::sendEvent(widget,&event);}
        }else if(phase==31){
            pointer(QEvent::MouseButtonRelease,dropAt);
            if(widget->property("categoryPickerOpen").toBool() || widget->property("taskDragging").toBool() || w.task(id).value("projectId").toString()!=toCategory.mid(8))return fail("Esc closes complete chooser without moving");
        }else if(phase==32){
            if(!QMetaObject::invokeMethod(widget,"openSmallTask",Q_ARG(QVariant,id),Q_ARG(QVariant,QVariant::fromValue(find("widgetMore")))))return fail("open inspector for committed changes");
        }else if(phase==33){
            if(!inspector->property("visible").toBool() || !changeTitle(QStringLiteral("另一处已提交")))return fail("save outside clean inspector");
        }else if(phase==34){
            if(find("widgetInspectorTitle")->property("text")!=QStringLiteral("另一处已提交"))return fail("clean inspector must observe committed change");
            if(!click("widgetInspectorArrangement"))return fail("open shared arrangement in widget inspector");
        }else if(phase==35){
            if(!inspector->property("arrangementPage").toBool() || !find("widgetInspectorStartDate"))return fail("compact arrangement page is visible");
            find("widgetInspectorStartDate")->setProperty("text",w.dateOffset(3));
            if(!click("widgetInspectorCancelArrangementPage"))return fail("cancel compact arrangement");
        }else if(phase==36){
            if(inspector->property("arrangementPage").toBool() || inspector->property("dirty").toBool())return fail("cancel arrangement restores the draft checkpoint");
            find("widgetInspectorTitle")->setProperty("text",QStringLiteral("保留本地草稿"));
            find("widgetInspectorNotes")->setProperty("text",QStringLiteral("本地新增备注"));
            QMetaObject::invokeMethod(inspector,"markDirty");
            if(!changeTitle(QStringLiteral("另一处的更新")))return fail("save outside a dirty inspector");
        }else if(phase==37){
            if(!inspector->property("canReload").toBool() || find("widgetInspectorTitle")->property("text")!=QStringLiteral("保留本地草稿") ||
               w.task(id).value("title")!=QStringLiteral("另一处的更新"))return fail("a committed update must preserve the dirty inspector draft");
            if(!click("widgetInspectorReload"))return fail("reload committed snapshot");
        }else if(phase==38){
            auto* merge=find("widgetTaskConflict");
            if(!merge || !merge->property("visible").toBool() ||
               find("widgetInspectorTitle")->property("text")!=QStringLiteral("保留本地草稿"))
                return fail("conflict comparison must preserve the local draft");
            if(!click("widgetTaskConflict-latest-title") || !click("widgetTaskConflict-apply"))
                return fail("explicit conflict choice");
            if(find("widgetInspectorTitle")->property("text")!=QStringLiteral("另一处的更新") ||
               find("widgetInspectorNotes")->property("text")!=QStringLiteral("本地新增备注"))
                return fail("field merge must preserve independent local notes");
            if(w.task(id).value("remindAtUtc").toString().isEmpty() || !click("widgetInspectorArrangement"))return fail("open schedule with an existing absolute reminder");
        }else if(phase==39){
            auto* mode=find("widgetInspectorReminderMode");auto* start=find("widgetInspectorStartDate");
            if(!mode || !start || mode->property("currentIndex").toInt()!=2)return fail("load existing absolute reminder");
            start->setProperty("text",w.dateOffset(3));
            if(!QMetaObject::invokeMethod(mode,"activated",Q_ARG(int,1)))return fail("choose relative reminder");
            if(!click("widgetInspectorApplyArrangementPage"))return fail("apply reminder arrangement");
        }else if(phase==40){
            if(w.task(id).value("schedule").toMap().value("alertMinutes",-1).toInt()!=0)return fail("arrangement must already be saved before closing");
            if(!click("widgetInspectorClose"))return fail("close saved arrangement");
        }else if(phase==41){
            const auto task=w.task(id);const auto schedule=task.value("schedule").toMap();
            if(inspector->property("visible").toBool() || schedule.value("alertMinutes",-1).toInt()!=0 ||
               QDateTime::fromString(task.value("remindAtUtc").toString(),Qt::ISODateWithMs)<=QDateTime::currentDateTimeUtc())
                return fail("relative reminder must replace the absolute instant and retain the schedule offset");
            if(!click("widgetAdd"))return fail("open widget quick add");
            auto* quick=find("widgetQuickTitle");
            if(!quick)return fail("widget quick input missing");
            quick->setProperty("text",QStringLiteral("独立任务草稿"));
            if(!QMetaObject::invokeMethod(widget,"openSmallTask",Q_ARG(QVariant,id),Q_ARG(QVariant,QVariant::fromValue(find("widgetMore")))))return fail("reopen inspector");
        }else if(phase==42){
            if(!click("widgetInspectorTabs-segment-1"))return fail("click child task tab");
        }else if(phase==43){
            auto* child=qobject_cast<QQuickItem*>(find("widgetInspectorChildTitle"));
            if(!child || !child->isVisible() || !child->window())return fail("child composer did not open");
            child->forceActiveFocus();
            QInputMethodEvent preedit(QStringLiteral("01"),{});
            QCoreApplication::sendEvent(child,&preedit);
            if(!child->property("inputMethodComposing").toBool())return fail("child composer must receive IME preedit");
            maintenanceObservation=QObject::connect(&w,&TaskWorkspace::stateChanged,widget,[this,child]{
                if(!w.backgroundBusy())return;
                auto* submit=find("widgetQuickSubmit");
                observedBackground=true;
                stableBackground=stableBackground && find("widgetAdd")->property("enabled").toBool() && child->isEnabled() && child->hasActiveFocus() &&
                    child->property("inputMethodComposing").toBool() && submit && submit->property("enabled").toBool();
            });
            w.setInteractionActive(false);
            w.refreshClock();wait.restart();
        }else if(phase==44){
            if(!observedBackground && wait.elapsed()<1500)return {};
            QObject::disconnect(maintenanceObservation);
            if(!observedBackground || !stableBackground)return fail("background task must preserve composer focus and control styling");
            QInputMethodEvent commit;
            commit.setCommitString(QStringLiteral("01、展览方案"));
            QCoreApplication::sendEvent(find("widgetInspectorChildTitle"),&commit);
        }else if(phase==45){
            auto* child=qobject_cast<QQuickItem*>(find("widgetInspectorChildTitle"));
            if(!child || !child->hasActiveFocus() || child->property("text").toString()!=QStringLiteral("01、展览方案") ||
                find("widgetQuickTitle")->property("text").toString()!=QStringLiteral("独立任务草稿"))return fail("IME commit must stay in the child composer");
            QKeyEvent key(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier);
            QCoreApplication::sendEvent(child->window(),&key);
        }else if(phase==46){
            const auto children=w.subtaskChoices(id);
            if(children.size()!=1 || children.first().toMap().value("title").toString()!=QStringLiteral("01、展览方案"))return fail("child submit must save into the selected parent");
            auto* draft=find("widgetInspectorChildTitle");
            draft->setProperty("text",QStringLiteral("尚未提交的子任务"));
            const auto other=children.first().toMap().value("taskId").toString();
            if(!QMetaObject::invokeMethod(inspector,"loadTask",Q_ARG(QVariant,other),Q_ARG(QVariant,false)) ||
               !draft->property("text").toString().isEmpty())return fail("draft leaked to another parent");
            if(!QMetaObject::invokeMethod(inspector,"loadTask",Q_ARG(QVariant,id),Q_ARG(QVariant,false)) ||
               draft->property("text")!=QStringLiteral("尚未提交的子任务") || w.subtaskChoices(id).size()!=1)
                return fail("return to parent must restore the unsaved child draft");
            main->setProperty("forceQuit",true);
            main->close();
            auto* quitDialog=main->findChild<QObject*>("quitDraftConfirm");
            if(!quitDialog || !quitDialog->property("visible").toBool() ||
               draft->property("text")!=QStringLiteral("尚未提交的子任务"))
                return fail("quit must ask about child draft");
            QMetaObject::invokeMethod(quitDialog,"reject");
            if(main->property("forceQuit").toBool() || !main->isVisible() ||
               draft->property("text")!=QStringLiteral("尚未提交的子任务"))
                return fail("continue using must preserve windows and draft");
            QVariant protectedExit;
            if(!QMetaObject::invokeMethod(inspector,"protectClose",Q_RETURN_ARG(QVariant,protectedExit),Q_ARG(QVariant,QVariant())) ||
               !protectedExit.toBool() || !inspector->property("visible").toBool() ||
               inspector->property("localError").toString().isEmpty())
                return fail("exit must preserve unsubmitted child text");
            draft->setProperty("text",QString());
            inspector->setProperty("afterSave",QStringLiteral("child:")+other);
            if(!QMetaObject::invokeMethod(inspector,"performAction") ||
               inspector->property("original").toMap().value("taskId")!=other)
                return fail("child navigation identity");
            inspector->setProperty("afterSave",QStringLiteral("parent"));
            if(!QMetaObject::invokeMethod(inspector,"performAction") ||
               inspector->property("original").toMap().value("taskId")!=id ||
               inspector->property("selectedTab").toInt()!=1)
                return fail("child return must restore parent tab");
            auto* engine=qjsEngine(inspector);
            if(!engine)return fail("exit continuation engine");
            draft->setProperty("text",QStringLiteral("退出时保存的子任务"));
            const auto leave=engine->evaluate(QStringLiteral("(function(){})"));
            if(!QMetaObject::invokeMethod(inspector,"protectClose",Q_ARG(QVariant,QVariant::fromValue(leave))))
                return fail("save child draft before exit");
        }else if(phase==47){
            if(inspector->property("visible").toBool() || w.subtaskChoices(id).size()!=2)
                return fail("save and exit must submit child draft before closing");
            const auto* catalog=w.widgetCategoryRows();
            const int before=catalog->indexOf(fromCategory), after=catalog->indexOf(toCategory);
            if(before<0 || after<0)return fail("sibling reorder fixtures disappeared");
            if(before>after){
                if(preparedReorderFixture)return fail("sibling reorder fixture did not settle");
                preparedReorderFixture=true;
                if(!w.dropWidgetCategory(fromCategory,catalog->entry(before).value("rowVersion").toLongLong(),
                                         toCategory,catalog->entry(after).value("rowVersion").toLongLong(),
                                         false,w.widgetProfileToken()))return fail("prepare fixture order before the pointer reorder");
                return {};
            }
            w.setWidgetShowShortcuts(true);w.setWidgetContext(toCategory);widget->resize(640,600);
        }else if(phase==48){
            auto* rail=find("widgetCategoryNavigation");
            auto* viewport=qobject_cast<QQuickItem*>(find("widgetCategoryRailList"));
            if(!rail || !viewport || !QMetaObject::invokeMethod(rail,"revealCategory",Q_ARG(QVariant,fromCategory)))
                return fail("reveal sibling reorder target");
            rail->setProperty("peekKey",toCategory);
            widget->grabWindow();
            auto* source=qobject_cast<QQuickItem*>(find("widgetShortcut-"+toCategory));
            auto* target=qobject_cast<QQuickItem*>(find("widgetShortcut-"+fromCategory));
            if(!source || !target || !source->isVisible() || !target->isVisible())return fail("category drag fixtures");
            const auto at=source->mapToScene(QPointF(source->width()/2,source->height()/2));
            dropAt=target->mapToScene(QPointF(target->width()/2,target->height()/3));
            const QRectF visible(QPointF(),viewport->size());
            if(!visible.contains(viewport->mapFromScene(at)) || !visible.contains(viewport->mapFromScene(dropAt)))
                return fail("both sibling bookmarks must be inside the scroll viewport before drag");
            pointer(QEvent::MouseMove,at);pointer(QEvent::MouseButtonPress,at);pointer(QEvent::MouseMove,at+QPointF(24,0));pointer(QEvent::MouseMove,dropAt);
            if(!widget->property("categoryDragging").toBool())return fail("category drag starts from its row");
        }else if(phase==49){
            capture(widget,"category-order-preview");pointer(QEvent::MouseButtonRelease,dropAt);
        }else if(phase==50){
            QStringList keys;for(const auto& entry:w.widgetCategories())keys.append(entry.toMap().value("key").toString());
            if(keys.indexOf(toCategory)>=keys.indexOf(fromCategory) || widget->property("categoryDragging").toBool())return fail("category drop commits the shared order once");
            if(find("widgetCategoryNavigation")->property("peekEntry").toBool() || w.widgetContext()!=toCategory)
                return fail("category drag closes the expanded name and keeps the current task scope");
            w.setPreference("widgetShowCompletedInCategory",true);w.changeState(id,w.task(id).value("rowVersion").toLongLong(),"complete");
        }else if(phase==51){
            if(w.widgetCompletedCount()!=3 || w.widgetOpenCount()!=0 || !w.firstWidgetTitle().isEmpty())return fail("completed widget projection and pending count");
            if(!find("widgetCompletedSection") || !click("widgetCompletedSection"))return fail("collapse completed group");
        }else if(phase==52){
            if(w.widgetCompletedExpanded() || w.widgetTasks()->rowCount()!=0 || !click("widgetCompletedExpand"))return fail("collapsed completed group preserves its entry");
        }else if(phase==53){
            capture(widget,"completed-group");
            if(!w.widgetCompletedExpanded() || !click("widgetComplete-"+id))return fail("completed checkbox restores pending");
        }else if(phase==54){
            if(w.task(id).value("taskStatus")!="OPEN" || w.widgetOpenCount()<1)return fail(QString("restore pending persists: status=%1 count=%2 error=%3 expanded=%4").arg(w.task(id).value("taskStatus").toString()).arg(w.widgetOpenCount()).arg(w.errorText()).arg(find("widgetCategoryNavigation")->property("expanded").toBool()));
            auto* draft=find("widgetQuickTitle");draft->setProperty("text",QString());draft->setProperty("text",QStringLiteral("维护期间排队保存"));
            maintenanceObservation=QObject::connect(&w,&TaskWorkspace::stateChanged,widget,[this]{
                if(!w.backgroundBusy() || queuedDuringMaintenance)return;
                queuedDuringMaintenance=true;QMetaObject::invokeMethod(widget,"submitTask");
                queuedSubmissionObserved=!widget->property("queuedQuickSubmit").toMap().isEmpty();
            });
            w.setInteractionActive(false);w.refreshClock();wait.restart();
        }else if(phase==55){
            int saved=0;for(const auto& task:w.widgetTasks()->items())if(task.title==QStringLiteral("维护期间排队保存"))++saved;
            if(saved==0 && wait.elapsed()<3000)return {};
            QObject::disconnect(maintenanceObservation);
            if(!queuedDuringMaintenance || !queuedSubmissionObserved || saved!=1 || !find("widgetQuickTitle")->property("text").toString().isEmpty())return fail("maintenance submission must queue once and clear only after save");
            finished=true;return QStringLiteral("DONE");
        }
        ++phase;return {};
    }
private:
    bool changeTitle(const QString& title){
        const auto item=w.task(id);
        return w.saveTask(id,item.value("rowVersion").toLongLong(),title,item.value("notes").toString(),
            item.value("planningState").toString(),item.value("storedStartOn").toString(),item.value("storedEndOn").toString(),item.value("todayFocus").toBool());
    }
    QString categoryKey(const QString& title){for(const auto& value:w.widgetCategories())if(value.toMap().value("title").toString()==title)return value.toMap().value("key").toString();return {};}
    void pointer(QEvent::Type type,const QPointF& at){QMouseEvent event(type,at,widget->mapToGlobal(at.toPoint()),type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,type==QEvent::MouseButtonRelease?Qt::NoButton:Qt::LeftButton,Qt::NoModifier);QCoreApplication::sendEvent(widget,&event);}
    bool startDrag(const QString& name){
        const auto categoryPrefix=QStringLiteral("widgetShortcut-");
        if (name.startsWith(categoryPrefix)) {
            auto* rail=find("widgetCategoryNavigation");
            if (!rail || !QMetaObject::invokeMethod(rail,"revealCategory",Q_ARG(QVariant,name.mid(categoryPrefix.size())))) return false;
            widget->grabWindow();
        }
        auto* source=qobject_cast<QQuickItem*>(find("widgetTaskGesture-"+id));auto* target=qobject_cast<QQuickItem*>(find(name));
        if(!source || !target || !source->isVisible() || !target->isVisible())return false;
        // Return from the temporary navigation overlay before grabbing a task.
        source->forceActiveFocus(Qt::OtherFocusReason);
        const auto at=source->mapToScene(QPointF(source->width()/2,source->height()/2));dropAt=target->mapToScene(QPointF(target->width()/2,target->height()/2));
        pointer(QEvent::MouseMove,at);pointer(QEvent::MouseButtonPress,at);pointer(QEvent::MouseMove,at+QPointF(-24,0));pointer(QEvent::MouseMove,dropAt);return true;
    }
    QObject* find(const QString& name){
        QList<QObject*> queue{widget};QSet<QObject*> seen;
        while(!queue.isEmpty()){auto* value=queue.takeFirst();if(!value || seen.contains(value))continue;seen.insert(value);if(value->objectName()==name)return value;queue.append(value->children());if(auto* item=qobject_cast<QQuickItem*>(value))for(auto* child:item->childItems())queue.append(child);if(auto* window=qobject_cast<QQuickWindow*>(value))queue.append(window->contentItem());}return nullptr;
    }
    bool click(const QString& name){
        auto* item=qobject_cast<QQuickItem*>(find(name));if(!item || !item->isVisible() || !item->isEnabled() || !item->window())return false;
        qInfo()<<"workflow click"<<name<<item->size()<<item->window()->geometry()<<item->mapToScene(QPointF(item->width()/2,item->height()/2));
        const auto local=item->mapToScene(QPointF(item->width()/2,item->height()/2));auto* window=item->window();const QPointF global=window->mapToGlobal(local.toPoint());
        for(const auto type:{QEvent::MouseMove,QEvent::MouseButtonPress,QEvent::MouseButtonRelease}){
            QMouseEvent event(type,local,global,type==QEvent::MouseMove?Qt::NoButton:Qt::LeftButton,type==QEvent::MouseButtonPress?Qt::LeftButton:Qt::NoButton,Qt::NoModifier);
            QCoreApplication::sendEvent(window,&event);
        }
        return true;
    }
    void capture(QQuickWindow* window,const QString& name){if(!shot.isEmpty())window->grabWindow().save(shot+"."+name+".png");}
    void capturePopup(QObject* popup,const QString& name){if(auto* item=qvariant_cast<QQuickItem*>(popup->property("contentItem"));item && item->window())capture(item->window(),name);}
    TaskWorkspace& w;WidgetViewModel& c;QQuickWindow* main;QQuickWindow* widget;QString shot,id,key,fromCategory,toCategory,fullCategory;QPointF dropAt;int phase=0,width=0,editCycle=0,saveCycle=0,fixtureCount=0;QElapsedTimer wait;
    bool preparedReorderFixture=false;
    bool finished=false;
    bool observedBackground=false,stableBackground=true,queuedDuringMaintenance=false,queuedSubmissionObserved=false;
    QMetaObject::Connection maintenanceObservation;
};
}
