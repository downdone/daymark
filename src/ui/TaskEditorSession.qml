import QtQuick

QtObject {
    property string taskId: ""
    property real version: 0
    property bool dirty: false
    property bool saving: false
    property bool saveError: false
    property var pendingAction: null
    property string savingTaskId: ""
    property bool expanded: false
    property point anchor: Qt.point(0, 0)
    property point sourcePoint: Qt.point(-1, -1)
    property Item sourceRow: null
    property string sourceId: ""
    property bool sourceFromList: true
    property bool hasSource: false
    property bool sourceLocated: false
    property bool positionedManually: false
    id: root
    required property TaskWorkspace taskWorkspace
    required property TaskDraftState draftState
    required property TaskConflictDialog conflictDialog
    required property var timeFields
    required property var timing
    signal applySnapshot(var item)

    property string editProfile: ""
    property string editConflict: ""
    property bool editCanReload: false
    property string editStatus: "OPEN"
    property string draftReminderZone: "UTC"
    property bool draftTodayFocus: false
    property bool draftDatesDirty: false
    property string originalStartOn: ""
    property string originalEndOn: ""
    property bool timeDatesDiffer: false
    property string draftPlanningState: "ACTIVE"
    property bool draftEvening: false
    property bool fillingDraft: false
    property var baseEditorTask:({})
    property var baseEditorDraft:({})
    function editorMeta() {
        return {planning:draftPlanningState,today:draftTodayFocus,evening:draftEvening,
            storedStart:originalStartOn,storedEnd:originalEndOn,zone:draftReminderZone}
    }
    function restoreEditorDraft(value,latest) {
        fillingDraft=true
        draftState.apply(value,latest)
        const meta=value.arrangement.meta
        draftPlanningState=meta.planning;draftTodayFocus=meta.today;draftEvening=meta.evening
        originalStartOn=meta.storedStart;originalEndOn=meta.storedEnd;draftReminderZone=meta.zone
        draftDatesDirty=value.arrangement.datesEdited || timing.timeDirty
        fillingDraft=false;dirty=true
    }
    function resolveEditorConflict() {
        if(!editCanReload || taskWorkspace.busy || editProfile!==taskWorkspace.profileGeneration)return
        if(timeFields.opened){timeFields.finish(true);if(timeFields.opened)return}
        const latest=taskWorkspace.task(taskId)
        if(!latest.taskId)return
        const profile=editProfile,base=baseEditorDraft,oldTask=baseEditorTask
        const mine=draftState.capture(editorMeta())
        root.applySnapshot(latest)
        const remote=draftState.capture(editorMeta())
        restoreEditorDraft(mine,latest)
        baseEditorTask=oldTask;baseEditorDraft=base;version=oldTask.rowVersion
        editConflict=qsTr("任务在另一处有修改，请合并后保存。");editCanReload=true
        conflictDialog.begin(base,mine,remote,function(merged){
            const current=taskWorkspace.task(latest.taskId)
            if(profile!==taskWorkspace.profileGeneration || current.rowVersion!==latest.rowVersion){
                editConflict=qsTr("合并期间任务又有更新，请重新比较。")
                return
            }
            root.applySnapshot(latest)
            restoreEditorDraft(merged,latest)
        })
    }
}
