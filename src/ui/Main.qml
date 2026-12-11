pragma ComponentBehavior: Bound
import QtQuick
import DaymarkStyle as DS
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: mainWindow
    required property WidgetViewModel widgetController
    required property TaskWorkspace taskWorkspace
    required property StartupController startupController
    required property WindowChromeController windowChrome
    WindowChrome {
        id: mainChrome; objectName: "mainChrome"
        window: mainWindow; controller: mainWindow.windowChrome; dark: Theme.dark
        titleBar: integratedHeader
        interactiveItems: [sidebarToggle, headerActions, workspaceBack]
        buttonStrip: mainCaption.item ? (mainCaption.item as DaymarkTitleBar).buttonStrip : null
        maximizeButton: mainCaption.item ? (mainCaption.item as DaymarkTitleBar).maximizeButton : null
    }


    property var updateController: null
    property bool updateNoticeVisible: false
    property Item updateReturnFocus: null
    property bool updateCloseIntent: false
    readonly property string headerMetadataText: !taskContentVisible ? "" : search.text.trim().length>0 ? (taskWorkspace.view==="trash" ? qsTr("搜索最近删除 · %1 项结果") : taskWorkspace.view==="completed" ? qsTr("搜索已完成 · %1 项结果") : taskWorkspace.view==="cancelled" ? qsTr("搜索已取消 · %1 项结果") : taskWorkspace.view==="logbook" ? qsTr("搜索已完成与已取消 · %1 项结果") : qsTr("全局任务搜索 · %1 项结果")).arg(taskWorkspace.tasks.count) : taskWorkspace.view==="today" ? taskWorkspace.localToday+qsTr(" · 待办 %1 · 完成 %2").arg(taskWorkspace.todayTasks.count).arg(taskWorkspace.completedToday) : ""
    function dismissUpdateNotice() {
        const returnFocus=updateNoticeOwnsFocus(activeFocusItem) ? updateReturnFocus : null
        updateNoticeVisible=false
        if(returnFocus)returnFocus.forceActiveFocus(Qt.OtherFocusReason)
        updateReturnFocus=null
    }
    function updateNoticeOwnsFocus(item) {
        if(!updateNotice.item)return false
        while(item && item!==updateNotice.item)item=item.parent
        return !!item
    }
    function restartFromUpdateNotice() {
        const controller=updateController
        if(!controller || controller.busy)return
        dismissUpdateNotice()
        controller.restart()
    }
    Connections {
        target: mainWindow.updateController
        function onUpdateReady() {
            if(!mainWindow.updateNoticeVisible)mainWindow.updateReturnFocus=mainWindow.activeFocusItem
            mainWindow.updateNoticeVisible=true
        }
    }
    Loader {
        id: updateNotice
        objectName: "updateNoticeHost"
        z: 1000
        x: Math.max(16, mainWindow.width-width-16)
        y: Math.max(16,mainWindow.contentItem.height-height-(pageFooter.visible ? Theme.pagePadding+Math.max(Theme.controlHeight,pageFooter.height)+12 : 16))
        width: Math.min(440*Math.min(1.5,Theme.scale), Math.max(0,mainWindow.width-mainWindow.sidebarWidth-32))
        height: item ? (item as Item).implicitHeight : 0
        active: mainWindow.updateNoticeVisible && !!mainWindow.updateController && mainWindow.updateController.ready
        visible: active
        sourceComponent: Pane {
            objectName: "updateReadyNotice"
            padding: 16
            Accessible.role: Accessible.AlertMessage
            Accessible.name: qsTr("更新已就绪")
            Accessible.description: updateMessage.text
            background: Rectangle {
                objectName: "updateReadySurface"
                radius: Theme.panelRadius
                color: Theme.primaryFill
                border.color: Theme.accent
                border.width: Theme.highContrast ? 2 : 1
            }
            contentItem: ColumnLayout {
                spacing: Theme.fieldGap
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    Rectangle {
                        Layout.alignment: Qt.AlignTop
                        Layout.preferredWidth: 32; Layout.preferredHeight: 32
                        radius: 16; color: Theme.accent
                        AppIcon {anchors.centerIn: parent; width: 20; height: 20; name: "check"; ink: Theme.accentText; Accessible.ignored: true}
                    }
                    ColumnLayout {
                        Layout.fillWidth: true; Layout.minimumWidth: 0
                        spacing: Theme.textLineGap
                        Label {text: qsTr("更新已就绪");font.pixelSize: Theme.headingSize;font.weight: Font.DemiBold;Layout.fillWidth: true;wrapMode: Text.Wrap}
                        Label {
                            id: updateMessage; objectName: "updateReadyMessage"
                            text: mainWindow.updateController && mainWindow.updateController.availableVersion.length>0 ? qsTr("版本 %1 已安装。\n重启后生效，当前编辑会先保存。").arg(mainWindow.updateController.availableVersion) : qsTr("新版已安装。\n重启后生效，当前编辑会先保存。")
                            color: Theme.text; Layout.fillWidth: true; wrapMode: Text.Wrap
                        }
                    }
                }
                RowLayout {
                    Layout.alignment: Qt.AlignRight
                    spacing: Theme.gap
                    Button {
                        objectName: "deferUpdate";text: qsTr("稍后");flat: true
                        Keys.onReturnPressed: function(event) {if(!event.isAutoRepeat)clicked()}
                        Keys.onEnterPressed: function(event) {if(!event.isAutoRepeat)clicked()}
                        onClicked: mainWindow.dismissUpdateNotice()
                    }
                    Button {
                        objectName: "restartUpdate";text: qsTr("立即重启");highlighted: true
                        enabled: !!mainWindow.updateController && !mainWindow.updateController.busy
                        Keys.onReturnPressed: function(event) {if(!event.isAutoRepeat)clicked()}
                        Keys.onEnterPressed: function(event) {if(!event.isAutoRepeat)clicked()}
                        onClicked: mainWindow.restartFromUpdateNotice()
                    }
                }
            }
        }
    }
    header: Item {
        id: integratedHeader; objectName: "integratedHeader"
        height: pageToolbar.reservedHeight+24
        FontMetrics {id: pageTitleMetrics; font: pageTitleLabel.font}
        Rectangle {anchors.fill: parent; color: Theme.content}
        Rectangle {width: mainWindow.sidebarWidth; height: parent.height; color: Theme.sidebar}
        Item {
            width: mainWindow.sidebarWidth; height: parent.height
            RowLayout {
                id: brandHeader
                objectName: "sidebarBrandHeader"
                readonly property real wordmarkWidth: Math.max(0,Math.min(120*Math.min(1.25,Theme.scale),mainWindow.sidebarWidth-64))
                anchors.fill: parent; anchors.leftMargin: mainWindow.taskWorkspace.preferences.sidebarCollapsed ? 4 : 10; anchors.rightMargin: anchors.leftMargin; spacing: 8
                BrandWordmark {objectName:"sidebarWordmark";visible:!mainWindow.taskWorkspace.preferences.sidebarCollapsed;Layout.preferredWidth:brandHeader.wordmarkWidth;Layout.preferredHeight:brandHeader.wordmarkWidth*58/274;Layout.alignment:Qt.AlignVCenter;Layout.leftMargin:2}
                Item {visible:!mainWindow.taskWorkspace.preferences.sidebarCollapsed;Layout.fillWidth:true}
                IconToolButton {id: sidebarToggle; objectName: "toggleSidebar";Accessible.name: mainWindow.taskWorkspace.preferences.sidebarCollapsed ? qsTr("显示导航") : qsTr("收起导航");contentItem: AppIcon {name: "sidebar"} onClicked: mainWindow.taskWorkspace.setPreference("sidebarCollapsed",!mainWindow.taskWorkspace.preferences.sidebarCollapsed)}
            }
        }
        RowLayout {
            id: pageToolbar
            objectName: "pageToolbar"
            readonly property real reservedHeight: Math.max(36,Theme.controlHeight,pageTitleMetrics.height)
            x: mainWindow.sidebarWidth + Theme.pagePadding
            y: (parent.height-height)/2; height: reservedHeight
            width: Math.max(0,mainWindow.width-x-Theme.pagePadding-Math.max(146,mainWindow.detailDocked ? mainWindow.detailWidth+Theme.pagePadding+16 : 0))
            WidgetAction {id: workspaceBack; objectName: "returnFromWorkspacePage";visible: mainWindow.toolPageVisible;symbol: "left";description: qsTr("返回之前的内容");onClicked: mainWindow.returnToContent()}
            RowLayout {
                id:pageHeading
                readonly property bool inlineMetadata: width>=360*Theme.scale
                readonly property bool showsCount: inlineMetadata && mainWindow.taskContentVisible && !mainWindow.headerMetadataText
                readonly property bool showingSearch: mainWindow.taskContentVisible && search.text.trim().length>0
                readonly property string smartScope: {
                    const scope=mainWindow.taskWorkspace.scope
                    if(scope==="upcoming")return "scheduled"
                    if(scope==="anytime")return "all"
                    if(scope==="cancelled" || scope==="logbook")return "completed"
                    return scope
                }
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.minimumHeight: 0
                Layout.fillHeight: true
                Layout.alignment: Qt.AlignVCenter
                spacing: 12
                Label {
                id:pageTitleLabel
                objectName: "pageTitle"
                text: pageHeading.showingSearch ? qsTr("搜索结果") : mainWindow.currentViewTitle()
                font.pixelSize: Theme.pageTitleSize
                color: mainWindow.toolPageVisible || pageHeading.showingSearch
                    ? Theme.text : (Theme.smartBadgeColors[pageHeading.smartScope] || Theme.text)
                elide: Text.ElideRight
                font.weight: Font.DemiBold
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                }
                Label {
                    objectName: "headerMetadata"
                    Layout.minimumWidth: 0
                    Layout.maximumWidth: pageHeading.width*0.6
                    visible: pageHeading.inlineMetadata && text.length>0
                    font.pixelSize: Theme.captionSize;color: Theme.secondary;elide: Text.ElideRight
                    text: mainWindow.headerMetadataText
                }
                Label {
                    objectName: "pageTaskCount"
                    visible: pageHeading.showsCount
                    text: mainWindow.taskWorkspace.tasks.count.toString()
                    Accessible.name: qsTr("%1 项任务").arg(text)
                    font.pixelSize: Theme.pageCountSize
                    font.weight: Font.Normal
                    color: pageTitleLabel.color
                }
            }
            RowLayout {
            id:headerActions; Layout.alignment:Qt.AlignVCenter
            spacing:Theme.gap
            Button {visible:mainWindow.taskContentVisible && ["completed","cancelled"].indexOf(mainWindow.taskWorkspace.view)>=0;flat:true;text:mainWindow.taskWorkspace.view==="completed" ? qsTr("查看已取消") : qsTr("查看已完成");onClicked:mainWindow.changeView(mainWindow.taskWorkspace.view==="completed" ? "cancelled" : "completed")}
            WidgetAction {id:mainReminderButton;objectName:"mainReminderInboxButton";visible:mainWindow.taskContentVisible;symbol:"bell";description:qsTr("待处理提醒 %1项").arg(mainWindow.taskWorkspace.pendingReminderCount);onClicked:mainReminderInbox.openAt(this)}
            BusyIndicator { running: mainWindow.taskWorkspace.busy && !mainWindow.taskWorkspace.backgroundBusy; visible: running; Layout.preferredWidth: 28; Layout.preferredHeight: 28 }
            WidgetAction {visible: mainWindow.taskContentVisible;symbol: "search";description: mainWindow.searchExpanded ? qsTr("关闭搜索") : qsTr("搜索任务");checked: mainWindow.searchExpanded || search.text.length>0;onClicked: {if(mainWindow.searchExpanded || search.text.length>0){search.clear();mainWindow.searchExpanded=false;taskList.forceActiveFocus()}else{mainWindow.searchExpanded=true;search.forceActiveFocus()}}}
            WidgetAction {visible: mainWindow.taskContentVisible;symbol: "filter";description: (mainWindow.selectedTag || mainWindow.selectedProject) ? qsTr("清除筛选") : mainWindow.filtersExpanded ? qsTr("收起筛选") : qsTr("筛选任务");checked: mainWindow.filtersExpanded || !!mainWindow.selectedTag || !!mainWindow.selectedProject;onClicked: {if(mainWindow.selectedTag || mainWindow.selectedProject){mainWindow.selectedTag="";mainWindow.selectedProject="";mainWindow.taskWorkspace.setTagFilter("");mainWindow.taskWorkspace.setProjectFilter("");mainWindow.filtersExpanded=false}else mainWindow.filtersExpanded=!mainWindow.filtersExpanded}}
            RowLayout {
                id: contentViewSwitch;objectName:"contentViewSwitch";visible:!mainWindow.toolPageVisible
                Layout.minimumWidth:Theme.controlHeight;Layout.maximumWidth:Theme.controlHeight;spacing:0
                WidgetAction {objectName:"showListView";visible:mainWindow.calendarVisible;Layout.fillWidth:true;symbol:"list";description:qsTr("切换到列表视图");checked:!mainWindow.calendarVisible;onClicked:mainWindow.changeView(mainWindow.taskWorkspace.scope)}
                WidgetAction {objectName:"showCalendarView";visible:!mainWindow.calendarVisible;Layout.fillWidth:true;symbol:"calendar";description:qsTr("切换到日历视图");checked:mainWindow.calendarVisible;enabled:["trash","logbook","completed","cancelled"].indexOf(mainWindow.taskWorkspace.scope)<0;onClicked:mainWindow.changeView(mainWindow.taskWorkspace.calendarScale)}
            }
            IconToolButton {
                objectName:"pageOptionsAction"
                Accessible.name: qsTr("列表显示与更多操作")
                checked: mainWindow.taskWorkspace.includeCompleted && (search.text.trim().length>0 || mainWindow.taskWorkspace.view.startsWith("project:"))
                contentItem: AppIcon {name: "more"}
                onClicked: pageMenu.open()
                DS.Menu {
                    id: pageMenu
                    x: parent.width-width
                    y: parent.height
                    MenuItem {objectName:"toggleListSubtasks";visible:mainWindow.taskContentVisible && !mainWindow.taskWorkspace.smartView;text:qsTr("显示子任务");checkable:true;checked:mainWindow.taskWorkspace.preferences.listShowSubtasks;onTriggered:mainWindow.navigateSafely(function(){quickEditor.close();mainWindow.taskWorkspace.setPreference("listShowSubtasks",!mainWindow.taskWorkspace.preferences.listShowSubtasks)})}
                    MenuItem {objectName:"includeCompletedOption";visible:mainWindow.taskContentVisible && (search.text.trim().length>0 || mainWindow.taskWorkspace.view.startsWith("project:"));text:qsTr("显示已完成和已取消");checkable:true;checked:mainWindow.taskWorkspace.includeCompleted;onTriggered:mainWindow.navigateSafely(function(){mainWindow.taskWorkspace.includeCompleted=!mainWindow.taskWorkspace.includeCompleted})}
                    DS.MenuSeparator {}
                    MenuItem {objectName:"toggleTaskSelection";text:mainWindow.batchMode ? qsTr("退出多选") : qsTr("选择多个任务…");enabled:mainWindow.taskContentVisible;onTriggered:mainWindow.toggleTaskSelectionMode()}

                    DS.MenuSeparator {}
                    MenuItem {objectName:"openReminderHistory";text:qsTr("提醒记录…");onTriggered:mainWindow.openTool("notifications")}
                    MenuItem {objectName: "showRepeatingTasks";text: qsTr("循环任务");visible: mainWindow.taskContentVisible;onTriggered: mainWindow.openTool("recurrence")}
                    MenuItem {objectName: "editCurrentCatalog";text: mainWindow.taskWorkspace.scope.startsWith("tag:") ? qsTr("编辑当前标签…") : qsTr("编辑当前分类…");visible: mainWindow.taskContentVisible && mainWindow.taskWorkspace.view.indexOf(":")>=0;onTriggered: mainWindow.editCurrentCatalog()}
                    DS.MenuSeparator {}
                    MenuItem {text: qsTr("重新加载");enabled: !mainWindow.taskWorkspace.busy;onTriggered: mainWindow.navigateSafely(function(){editor.close();mainWindow.taskWorkspace.reload()})}
                }
            }
        }
        }
        Loader {
            id: mainCaption; objectName: "mainCaption"
            anchors.right: parent.right; anchors.top: parent.top
            active: mainChrome.customEnabled && mainWindow.visible && mainWindow.visibility !== Window.FullScreen
            visible: active
            width: active && item ? (item as Item).implicitWidth : 0
            height: active ? parent.height : 0
            sourceComponent: DaymarkTitleBar {chrome: mainChrome; targetWindow: mainWindow; fullControls: true}
        }
    }

    objectName: "mainWindow"
    flags: Qt.platform.os === "windows" ? Qt.Window | Qt.WindowTitleHint | Qt.WindowSystemMenuHint | Qt.WindowMinMaxButtonsHint | Qt.WindowCloseButtonHint : Qt.Window
    width: 1120
    height: 720
    minimumWidth: 880
    minimumHeight: 580
    visible: false
    title: "Daymark"
    color: Theme.content
    font.pixelSize: Theme.bodySize
    font.family: Theme.fontFamily
    palette.window: Theme.content
    palette.windowText: Theme.text
    palette.base: Theme.content
    palette.text: Theme.text
    palette.placeholderText: Theme.secondary
    palette.button: Theme.sidebar
    palette.buttonText: Theme.text
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.accentText
    palette.mid: Theme.separator
    palette.dark: Theme.secondary
    Binding { restoreMode: Binding.RestoreNone; target: Theme; property: "mode"; value: mainWindow.taskWorkspace.themeMode }
    Binding { restoreMode: Binding.RestoreNone; target: Theme; property: "scale"; value: mainWindow.taskWorkspace.textScale }
    Binding { restoreMode: Binding.RestoreNone; target: Theme; property: "highContrast"; value: mainWindow.taskWorkspace.preferences.followSystemAccessibility ? mainWindow.taskWorkspace.systemAccessibility.highContrast : mainWindow.taskWorkspace.preferences.highContrast }
    Binding { restoreMode: Binding.RestoreNone; target: Theme; property: "compact"; value: mainWindow.taskWorkspace.preferences.compact }
    Binding {restoreMode: Binding.RestoreNone;target: DS.DesignTokens;property: "dragActive";value: !!mainWindow.draggedTaskRow || mainWindow.catalogDragActive || calendarPanel.timelineDragging || desktopCalendar.dragging || taskWidget.interacting || taskWidget.taskDragging || inspectorDrag.pressed}

    readonly property var viewCodes: ["today", "scheduled", "all", "important", "completed"]
    readonly property var viewNames: [qsTr("今天"), qsTr("计划"), qsTr("全部"), qsTr("特别关注"), qsTr("完成")]
    TaskEditorSession {id: editorSession}
    property alias editId: editorSession.taskId
    property string editorRootId: ""
    property string editorRootTitle: ""
    property string editorReturnTaskId: ""
    readonly property bool editorIsSubtask: !!(taskWorkspace.task(editId).parentTaskId || "")
    readonly property bool editorHasChildren: !!editId && taskWorkspace.subtaskChoices(editId).length>0
    property int editorTab: 0
    property alias editVersion: editorSession.version
    property string editProfile: ""
    property string editConflict: ""
    property bool editCanReload: false
    property string editStatus: "OPEN"
    property string draftReminderZone: "UTC"
    property alias draftDirty: editorSession.dirty
    property bool draftTodayFocus: false
    property bool draftDatesDirty: false
    property bool arrangementDirtyBefore: false
    property bool arrangementFocusBefore: false
    property bool arrangementEveningBefore: false
    property string arrangementPlanningBefore: ""
    readonly property var startDate: temporal.startField
    readonly property var deadline: temporal.endField
    readonly property var startDateGroup: temporal.startGroup
    readonly property var deadlineGroup: temporal.endGroup
    readonly property var reminder: temporal.reminderField
    readonly property var timingFields: temporal.timingFields
    readonly property bool dateTimeExpanded: temporal.opened
    property string originalStartOn: ""
    property string originalEndOn: ""
    property bool timeDatesDiffer: false
    property string draftPlanningState: "ACTIVE"
    property var pendingNavigationMove: ({})
    property bool draftEvening: false
    property alias editorSaveError: editorSession.saveError
    property alias editorSaving: editorSession.saving
    property Item quickFocusTarget: null
    property bool quickManualScroll: false
    property Item taskPointerRow: null
    property Item draggedTaskRow: null
    property Item completionRow: null
    property Item inlineRow: null
    property bool newInlineDraft: false
    property string inlineTemplate: ""
    property int inlineDraftGeneration: 0
    readonly property bool canCreateInline: taskContentVisible && taskWorkspace.ready && !taskWorkspace.busy && ["trash","completed","cancelled","logbook"].indexOf(taskWorkspace.view)<0
    property int inlineAttachAttempts: 0
    property bool inlineAttachWanted: false
    property var collapsedTaskIds: []
    property var collapsedCategoryIds: []
    property var catalogContextItem: ({})
    property Item catalogContextAnchor: null
    property bool catalogDragActive: false
    property Item draggedCatalogRow: null
    property bool fillingDraft: false
    property alias pendingAction: editorSession.pendingAction
    property bool shuttingDown: false
    property bool forceQuit: false
    property string quitChoice: ""
    property var quickQuitContinuation:null
    property var subtaskQuitContinuation:null
    function abortQuit(){
        forceQuit=false;quitChoice="";updateCloseIntent=false
        quickQuitContinuation=null;subtaskQuitContinuation=null
        if(updateController)updateController.cancelRestart()
    }
    readonly property bool hasSubtaskDrafts:newSubtask.text.trim().length>0 ||
        Object.keys(pendingSubtaskTitles).some(id=>pendingSubtaskTitles[id].trim().length>0)
    property string addedTaskId: ""
    property var baseEditorTask:({})
    property var baseEditorDraft:({})
    TaskDraftState {id:mainDraftState;titleField:editTitle;notesField:editNotes;timeFields:temporal;details:extraFields}
    TaskConflictDialog {id:mainConflictDialog;objectName:"mainTaskConflict";parent:Overlay.overlay;draftState:mainDraftState}
    function editorMeta() {
        return {planning:draftPlanningState,today:draftTodayFocus,evening:draftEvening,
            storedStart:originalStartOn,storedEnd:originalEndOn,zone:draftReminderZone}
    }
    function restoreEditorDraft(value,latest) {
        fillingDraft=true
        mainDraftState.apply(value,latest)
        const meta=value.arrangement.meta
        draftPlanningState=meta.planning;draftTodayFocus=meta.today;draftEvening=meta.evening
        originalStartOn=meta.storedStart;originalEndOn=meta.storedEnd;draftReminderZone=meta.zone
        draftDatesDirty=value.arrangement.datesEdited || timingFields.timeDirty
        fillingDraft=false;draftDirty=true
    }
    function resolveEditorConflict() {
        if(!editCanReload || taskWorkspace.busy || editProfile!==taskWorkspace.profileGeneration)return
        if(temporal.opened){temporal.finish(true);if(temporal.opened)return}
        const latest=taskWorkspace.task(editId)
        if(!latest.taskId)return
        const profile=editProfile,base=baseEditorDraft,oldTask=baseEditorTask
        const mine=mainDraftState.capture(editorMeta())
        applyEditorSnapshot(latest)
        const remote=mainDraftState.capture(editorMeta())
        restoreEditorDraft(mine,latest)
        baseEditorTask=oldTask;baseEditorDraft=base;editVersion=oldTask.rowVersion
        editConflict=qsTr("任务在另一处有修改，请合并后保存。");editCanReload=true
        mainConflictDialog.begin(base,mine,remote,function(merged){
            const current=taskWorkspace.task(latest.taskId)
            if(profile!==taskWorkspace.profileGeneration || current.rowVersion!==latest.rowVersion){
                editConflict=qsTr("合并期间任务又有更新，请重新比较。")
                return
            }
            applyEditorSnapshot(latest)
            restoreEditorDraft(merged,latest)
        })
    }
    Timer {id:addedTaskNoticeTimer;interval:7000;onTriggered:mainWindow.addedTaskId=""}
    Connections {
        target:mainWindow.taskWorkspace
        function onProfileGenerationChanged(){mainWindow.addedTaskId=""}
        function onTaskCreationCommitted(id,operation){
            if(operation==="create" || operation==="inlineCreate"){
                mainWindow.addedTaskId=mainWindow.taskWorkspace.taskIndex(id)<0 ? id : ""
                if(mainWindow.addedTaskId)addedTaskNoticeTimer.restart()
            }
        }
    }
    property bool batchMode: false
    property bool searchExpanded: false
    property bool filtersExpanded: false
        property string selectedTag: ""
    property string selectedProject: ""
    onSelectedTagChanged: clearTaskSelection()
    onSelectedProjectChanged: clearTaskSelection()
    property Item editorFocusTarget: null
    property bool editorManualScroll: false
    property string editorFocusLayoutKey: ""
    Binding {restoreMode: Binding.RestoreNone;target: mainWindow.taskWorkspace;property: "interactionActive";value: !!mainWindow.taskPointerRow || mainWindow.catalogDragActive || calendarPanel.timelineDragging || taskWidget.taskDragging || taskWidget.categoryDragging}
    Binding {restoreMode: Binding.RestoreNone;target: mainWindow.taskWorkspace;property:"syncApplyPaused";value:mainWindow.editorSaving || (organization.visible && organization.dirty) || mainWindow.taskWorkspace.interactionActive}
    readonly property bool editingActive: editor.visible || quickEditor.editing
    TaskSnapshotObserver {
        workspace:mainWindow.taskWorkspace;taskId:mainWindow.editId;profile:mainWindow.editProfile
        active:mainWindow.editingActive && !mainWindow.newInlineDraft && taskId.length>0
        dirty:mainWindow.draftDirty || temporal.opened || timingFields.modalOpen || inspectorPicker.active || quickEditor.pickerVisible
        saving:mainWindow.editorSaving
        onLatestAvailable:function(snapshot){mainWindow.applyEditorSnapshot(snapshot)}
        onConflict:function(message,canReload){mainWindow.editConflict=message;mainWindow.editCanReload=canReload}
    }
    readonly property bool transientMenuOpen: taskContextMenu.visible || libraryMenu.visible || libraryCreateMenu.visible || categoryContextMenu.visible || catalogDeleteConfirm.visible || pageMenu.visible || categorySectionMenu.visible || tagSectionMenu.visible || batchContextMenu.visible || trashContextMenu.visible || purgeConfirm.visible
    readonly property bool toolModalOpen: inspectorPicker.active || transientMenuOpen || catalogEdit.visible || deleteParentConfirm.visible || catalogCreate.visible || quickEditor.editing || organization.modalOpen || windowSettings.visible || accountWindow.visible || dataTools.visible || batchDialog.visible || firstClose.visible || datePicker.visible || leaveDialog.visible || confirmToday.visible || calendarPanel.modalOpen || temporal.pickerOpen || extraFields.parentPickerVisible
    property string toolPage: ""
    readonly property bool toolPageVisible: toolPage.length>0
    readonly property bool taskContentVisible: !toolPageVisible && !calendarVisible
    TaskSelection {id: taskSelection;objectName: "taskSelection";workspace: mainWindow.taskWorkspace}
    property alias batchSelection: taskSelection.items
    function toggleBatch(id,version) {
        taskSelection.toggle(id)
    }
    function clearTaskSelection(){batchMode=false;taskSelection.clear();taskList.keyboardNavigation=false}
    function selectTasks(id,modifiers) {
        navigateSafely(function(){
            const current=taskWorkspace.tasks.taskIdAt(taskList.currentIndex)
            editor.close()
            if(!taskSelection.anchorId && current)taskSelection.single(current)
            if(modifiers & Qt.ShiftModifier)taskSelection.range(id,!!(modifiers & Qt.ControlModifier))
            else taskSelection.toggle(id)
            batchMode=true;taskList.currentIndex=taskWorkspace.taskIndex(id);taskList.forceActiveFocus()
        })
    }
    function selectAllTasks(){navigateSafely(function(){editor.close();taskSelection.all();batchMode=true;taskList.currentIndex=taskWorkspace.taskIndex(taskSelection.currentId);taskList.forceActiveFocus()})}
    function toggleTaskSelectionMode(){navigateSafely(function(){editor.close();if(batchMode)clearTaskSelection();else{batchMode=true;taskSelection.clear();taskList.forceActiveFocus()}})}
    function selectionHasStatus(status) {
        return !!batchSelection && batchSelection.length>0 && taskSelection.revision>=0 && taskWorkspace.selectionHasStatus(batchSelection,status)
    }
    function openBatchAction(actionIndex){batchDialog.initialAction=actionIndex;batchDialog.selection=batchSelection.slice();batchDialog.open()}
    property var pendingImportantSelection: []
    function canToggleImportant() {
        if(taskWorkspace.busy || toolPageVisible || taskWorkspace.view==="trash" || transientMenuOpen || leaveDialog.visible || catalogCreate.visible || catalogEdit.visible || windowSettings.visible || dataTools.visible || batchDialog.visible || inspectorPicker.active || timingFields.modalOpen || extraFields.tagPickerVisible || extraFields.parentPickerVisible || quickEditor.pickerVisible || datePicker.visible)return false;
        if(editingActive){let owner=activeFocusItem;while(owner){if(owner===quickEditor || owner===editor)return true;owner=owner.parent;}return false;}
        return !toolModalOpen && !(activeFocusItem instanceof TextInput) && !(activeFocusItem instanceof TextEdit) && (batchSelection.length>0 || (calendarVisible ? !!calendarPanel.selectedTaskId : taskList.currentIndex>=0));
    }
    function toggleImportant() {
        if(editingActive){extraFields.setImportant(!extraFields.importantValue);return;}
        if(calendarVisible){runCalendarTaskAction(calendarPanel.selectedTaskId,"important");return;}
        if(batchSelection.length>0){
            const selected=batchSelection.slice();const value=!selected.every(item=>taskWorkspace.task(item.taskId).important);
            if(taskWorkspace.batchTasks(selected,"important",value ? "1" : "0"))pendingImportantSelection=selected;
        } else {const id=taskWorkspace.tasks.taskIdAt(taskList.currentIndex);if(id){const task=taskWorkspace.task(id);taskWorkspace.saveDetails(id,task.rowVersion,{important:!task.important});}}
    }
    function showTaskContext(id,x,y) {
        navigateSafely(function(){
            editor.close()
            if(!taskSelection.contains(id))taskSelection.single(id)
            taskList.currentIndex=taskWorkspace.taskIndex(id)
            batchMode=taskSelection.count>1
            const row=taskRowForVerification(id)
            if(!row)return
            row.forceActiveFocus()
            if(taskWorkspace.view==="trash"){const point=row.mapToItem(mainWindow.contentItem,x,y);trashContextMenu.popup(mainWindow.contentItem,point.x,point.y)}
            else if(batchMode){const point=row.mapToItem(mainWindow.contentItem,x,y);batchContextMenu.popup(mainWindow.contentItem,point.x,point.y)}
            else row.showContextMenu(x,y)
        })
    }
    TaskContextMenu {
        id:taskContextMenu
        workspace:mainWindow.taskWorkspace
        onCommandRequested:function(id,version,action,value){
            // Bind commands to the captured identity/version, never the selection.
            const task=mainWindow.taskWorkspace.task(id)
            if(!task.taskId || task.rowVersion!==version){close();return}
            if(action==="edit")mainWindow.openEditor(id)
            else if(action==="complete"){const row=mainWindow.taskRowForVerification(id);if(row)mainWindow.completeRow(row);else mainWindow.taskWorkspace.changeState(id,version,task.taskStatus==="OPEN"?"complete":"reopen")}
            else if(action==="delete")mainWindow.requestDeleteTask(id)
            else if(action==="view")mainWindow.moveTaskToNavigation(id,version,value)
            else if(action==="evening")mainWindow.setTaskEvening(id,value)
            else if(action==="move")mainWindow.taskWorkspace.moveTask(id,value)
            else if(action==="activate")mainWindow.taskWorkspace.saveTaskWithDetails(id,version,task.title,task.notes,"ACTIVE","","",false,{schedule:null})
            else mainWindow.taskWorkspace.saveDetails(id,version,action==="pin"?{pinned:value}:action==="important"?{important:value}:{remindAtUtc:"",reminderRepeat:"NONE"})
        }
    }
    readonly property bool calendarVisible: !toolPageVisible && taskWorkspace.calendarMode
    readonly property real sidebarWidth: taskWorkspace.preferences.sidebarCollapsed ? 44 : Math.min(288,232*Theme.scale)
    readonly property string accountEntryText: taskWorkspace.syncState.authenticated && taskWorkspace.syncState.login_label ? taskWorkspace.syncState.login_label : qsTr("登录")
    readonly property real detailWidth: Math.max(344,280*Theme.scale)
    readonly property bool detailDocked: false
    readonly property bool inspectorExpanded: editorSession.expanded

    function toggleInspectorSize() {
        const taskId=editId
        const titleFocused=editTitle.activeFocus
        const cursor=editTitle.cursorPosition
        const first=editTitle.selectionStart,last=editTitle.selectionEnd
        editorSession.expanded=!inspectorExpanded
        Qt.callLater(function(){
            if(!editor.visible || editId!==taskId)return
            if(titleFocused)editTitle.forceActiveFocus()
            editTitle.cursorPosition=cursor
            if(last>first)editTitle.select(first,last)
        })
    }
    function markDirty() { if (!fillingDraft) draftDirty = true }
    function prepareInspectorPosition(taskId,calendarAnchor) {
        editorSession.positionedManually=false
        editorSession.sourceId=taskId
        editorSession.sourceFromList=!calendarAnchor
        editorSession.sourceRow=calendarAnchor ? null : taskRowForVerification(taskId)
        if(editorSession.sourceRow)taskList.currentIndex=taskWorkspace.taskIndex(taskId)
        editorSession.hasSource=!!calendarAnchor || !!editorSession.sourceRow
        editorSession.sourceLocated=!!calendarAnchor
        if(calendarAnchor)editorSession.sourcePoint=mainWindow.contentItem.mapFromItem(null,calendarAnchor.x,calendarAnchor.y)
        else refreshInspectorSource()
    }
    function refreshInspectorSource() {
        const row=editorSession.sourceRow as TaskRow
        if(editorSession.positionedManually)return
        if(!row){if(editorSession.sourceFromList)editorSession.hasSource=false;return}
        const at=row.inspectorSourcePoint(mainWindow.contentItem)
        const local=mainWindow.contentItem.mapToItem(taskList,at.x,at.y)
        editorSession.hasSource=row.taskId===editorSession.sourceId && row.visible && local.y>=0 && local.y<=taskList.height
        if(editorSession.hasSource){editorSession.sourcePoint=at;editorSession.sourceLocated=true}
    }
    function openEditor(taskId) {
        const anchor=calendarVisible && calendarPanel.taskAnchor.x>0 ? calendarPanel.taskAnchor : null
        calendarPanel.taskAnchor=Qt.point(0,0)
        if(editingActive && editId===taskId){prepareInspectorPosition(taskId,anchor);editorManualScroll=false;quickEditor.close();editor.open();editTitle.forceActiveFocus();return}
        navigateSafely(function(){prepareInspectorPosition(taskId,anchor);editorManualScroll=false;loadEditor(taskId)})
    }
    function openQuickEditor(taskId) {
        if(editingActive && editId===taskId){if(quickEditor.editing)quickEditor.focusTitle();else editTitle.forceActiveFocus();return}
        navigateSafely(function(){
            loadEditor(taskId,true)
            if(editId!==taskId || taskWorkspace.busy)return
            inlineAttachWanted=true;inlineAttachAttempts=0;attachQuickRow()
        })
    }
    function inlineDraftFingerprint() {
        return JSON.stringify([editTitle.text,editNotes.text,startDate.text,deadline.text,draftTodayFocus,draftEvening,
            extraFields.detailsPatch(),temporal.detailsPatch(draftReminderZone)])
    }
    function cancelInlineDraft() {
        if(editorSaving)return
        newInlineDraft=false;++inlineDraftGeneration;draftDirty=false;editor.close()
        if(taskWorkspace.validationError)taskWorkspace.clearError()
    }
    function beginInlineTask() {
        if(!canCreateInline)return
        navigateSafely(function(){
            editor.close();clearTaskSelection();taskList.currentIndex=-1
            const item=taskWorkspace.listDraft()
            fillingDraft=true;newInlineDraft=true;++inlineDraftGeneration
            editId="";editVersion=0;editStatus="OPEN";editorRootId="";editorReturnTaskId="";editorTab=0
            editTitle.text=qsTr("新任务");editNotes.text=""
            startDate.text=item.startOn;deadline.text=item.deadlineOn;originalStartOn=item.startOn;originalEndOn=item.deadlineOn
            draftPlanningState=item.planningState;draftTodayFocus=!!item.todayFocus;draftEvening=!!item.evening
            reminder.loadTask({});draftReminderZone=taskWorkspace.systemTimeZone();editConflict="";editCanReload=false
            extraFields.loadTask(item);timingFields.loadTask(item);draftDatesDirty=false;timeDatesDiffer=false
            fillingDraft=false;draftDirty=false;editorSaveError=false
            if(taskWorkspace.validationError)taskWorkspace.clearError()
            inlineTemplate=inlineDraftFingerprint();quickManualScroll=false;quickEditor.open()
            Qt.callLater(function(){taskList.positionViewAtEnd();quickEditor.focusTitle()})
        })
    }
    function pointInInlineDraft(point) {
        if(!newInlineDraft || !quickEditor.editing || !taskList.footerItem)return false
        const at=taskList.footerItem.mapFromItem(taskList,point.x,point.y)
        return at.x>=0 && at.x<=taskList.footerItem.width && at.y>=0 && at.y<=taskList.footerItem.height
    }
    Timer {id: inlineAttachRetry;interval: 16;onTriggered: mainWindow.attachQuickRow()}
    function attachQuickRow() {
        if(!inlineAttachWanted)return
        const index=taskWorkspace.taskIndex(editId)
        if(index<0 || inlineAttachAttempts++>3){quickEditor.close();editor.open();return}
        taskList.currentIndex=index;taskList.positionViewAtIndex(index,ListView.Contain)
        const row=taskList.currentItem as TaskRow
        if(!row || row.taskId!==editId){inlineAttachRetry.restart();return}
        inlineRow=row;quickEditor.open()
    }
    Timer {
        interval: 16;repeat: true;running: !!mainWindow.draggedTaskRow
        onTriggered: {
            const row=mainWindow.draggedTaskRow as TaskRow;if(!row)return
            const point=row.dragPointIn(taskList),before=taskList.contentY
            const delta=point.x<0 || point.x>taskList.width ? 0 : point.y<40 ? -10 : point.y>taskList.height-40 ? 10 : 0
            if(delta){taskList.contentY=Math.max(taskList.originY,Math.min(taskList.contentY+delta,taskList.originY+taskList.contentHeight-taskList.height));row.compensateScroll(taskList.contentY-before)}
        }
    }

    Timer {
        interval: 16;repeat: true;running: !!mainWindow.draggedCatalogRow
        onTriggered: {const flick=navigationScroll.contentItem as Flickable;if(!flick || !mainWindow.draggedCatalogRow)return;const point=mainWindow.draggedCatalogRow.catalogDragPoint(flick);if(point.x<0 || point.x>flick.width)return;const delta=point.y<28 ? -8 : point.y>flick.height-28 ? 8 : 0;if(delta)flick.contentY=Math.max(flick.originY,Math.min(flick.originY+Math.max(0,flick.contentHeight-flick.height),flick.contentY+delta))}
    }
    Timer {id: quickFocusDelay;interval: 16;onTriggered: mainWindow.revealQuick(mainWindow.quickFocusTarget)}
    function revealQuick(item) {
        if(!quickEditor.editing || !item || quickManualScroll)return
        let owner=item;while(owner && owner!==quickEditor)owner=owner.parent
        if(!owner)return
        taskList.cancelFlick()
        // Keep the small expanded card together when it fits; otherwise reveal
        // the focused control in the one list viewport.
        const target=quickEditor.height+16<=taskList.height ? quickEditor : item
        const y=target.mapToItem(taskList.contentItem,0,0).y
        if(y<taskList.contentY)taskList.contentY=y
        else if(y+target.height>taskList.contentY+taskList.height)taskList.contentY=y+target.height-taskList.height+8
    }
    function completeRow(row) {
        const id=row.taskId
        const wasDone=row.isDone
        navigateSafely(function(){
            const task=taskWorkspace.task(id)
            if(!task.taskId)return
            const currentRow=taskList.itemAtIndex(taskWorkspace.taskIndex(id)) as TaskRow
            completionRow=currentRow
            if(currentRow && !wasDone)currentRow.prepareCompletion()
            editor.close();taskWorkspace.changeState(task.taskId,task.rowVersion,wasDone ? "reopen" : "complete")
        })
    }
    property var pendingSubtaskTitles: ({})
    function loadEditor(taskId,inlineMode) {
        const item=taskWorkspace.task(taskId)
        if(!inlineMode && !editor.visible && editorSession.sourceId!==taskId)prepareInspectorPosition(taskId,null)
        newSubtask.text=pendingSubtaskTitles[taskId] || "";editorRootId=taskId;editorRootTitle=item.title || "";editorReturnTaskId=item.parentTaskId && taskWorkspace.task(item.parentTaskId).taskId ? item.parentTaskId : "";editorTab=0;fillEditor(taskId,!inlineMode)
    }
    function openSubtask(taskId) {navigateSafely(function(){loadEditor(taskId)})}
    function returnToParentTasks() {
        const parentId=editorReturnTaskId
        navigateSafely(function(){if(parentId && taskWorkspace.task(parentId).taskId){loadEditor(parentId);editorTab=1;subtasks.refresh()}else editor.close()})
    }
    function returnFromDetails() {if(editorReturnTaskId)returnToParentTasks();else navigateSafely(function(){editor.close();if(mainWindow.calendarVisible)Qt.callLater(function(){calendarPanel.forceActiveFocus()})})}
    function selectEditorTab(index) {
        if(index===editorTab || (index===1 && editorIsSubtask && !editorHasChildren))return
        navigateSafely(function(){fillEditor(editorRootId);editorTab=index;if(index===1)subtasks.refresh()})
    }
    function fillEditor(taskId,present) {
        temporal.finish(false)
        toolPage=""
        const item = taskWorkspace.task(taskId)
        if (!item.taskId || !taskWorkspace.ready || taskWorkspace.busy) return
        taskHistoryDialog.close()
        inspectorPicker.close()
        quickEditor.close()
        startDate.closePicker();deadline.closePicker();reminder.closePicker()
        applyEditorSnapshot(item)
        if(taskWorkspace.validationError)taskWorkspace.clearError()
        if(present!==false){
            editor.open()
            const flick=editorScroll
            if(flick)flick.contentY=0
            editTitle.forceActiveFocus()
        }else editor.visible=false
    }
    function applyEditorSnapshot(item) {
        fillingDraft = true
        editId = item.taskId
        editVersion = item.rowVersion
        editProfile=taskWorkspace.profileGeneration
        editConflict="";editCanReload=false
        editStatus = item.taskStatus
        editTitle.text = item.title
        editNotes.text = item.notes
        draftPlanningState=item.planningState
        startDate.text = item.startOn
        deadline.text = item.deadlineOn
        originalStartOn=item.storedStartOn===undefined ? item.startOn : item.storedStartOn
        originalEndOn=item.storedEndOn===undefined ? item.deadlineOn : item.storedEndOn
        timeDatesDiffer=!!item.timeDatesDiffer
        draftDatesDirty=false;temporal.datesEdited=false
        mainWindow.draftTodayFocus = item.todayFocus
        mainWindow.draftEvening=item.evening
        reminder.loadTask(item);draftReminderZone=item.reminderRepeat && item.reminderRepeat!=="NONE" ? item.reminderZone : taskWorkspace.systemTimeZone()
        extraFields.loadTask(item);timingFields.loadTask(item)
        fillingDraft = false
        draftDirty = false
        editorSaveError=false
        baseEditorTask=item
        baseEditorDraft=mainDraftState.capture(editorMeta())
        if(editorTab===1)subtasks.refresh()
    }
    function reloadEditorSnapshot() {
        resolveEditorConflict()
    }
    property var backgroundNavigation:null
    function navigateSafely(action) {
        if(taskWorkspace.busy){if(editorSaving)pendingAction=action;else if(taskWorkspace.backgroundBusy)backgroundNavigation=action;return}
        if (organization.visible && organization.dirty) {organization.safely(action);return}
        if(newInlineDraft){
            if(inlineDraftFingerprint()===inlineTemplate){cancelInlineDraft();action();return}
            pendingAction=action;if(!saveEditor())pendingAction=null;return
        }
        if (quickEditor.editing && draftDirty) {
            pendingAction=action
            if(!saveEditor())pendingAction=null
        } else if (editingActive && draftDirty) {
            pendingAction = action
            if(!saveEditor())pendingAction=null
        } else action()
    }
    function requestDiscardEditor() {pendingAction=function(){editor.close()};leaveDialog.open()}
    function taskRowForVerification(id){const index=taskWorkspace.taskIndex(id);const row=index>=0 ? taskList.itemAtIndex(index) : null;return row && row.taskId===id ? row : null}
    function revealTaskForVerification(id){Qt.callLater(function(){const index=mainWindow.taskWorkspace.taskIndex(id);taskList.currentIndex=index;if(index>=0)taskList.positionViewAtIndex(index,ListView.Contain)})}
    function openArrangementForVerification(){temporal.startEditing()}
    function revealTimingForVerification(){temporal.startEditing();editorManualScroll=true;editorFocusDelay.stop();editorScroll.cancelFlick();const y=timingFields.mapToItem(editorFields,0,0).y;editorScroll.contentY=Math.max(0,Math.min(editorScroll.contentHeight-editorScroll.height,y));return timingFields.width>0}
    function saveEditor() {
        if(temporal.opened){temporal.finish(true);if(temporal.opened)return false}
        if(editorSaving || (!newInlineDraft && editProfile!==taskWorkspace.profileGeneration) || editConflict)return false
        const patch=Object.assign(extraFields.detailsPatch(),temporal.detailsPatch(draftReminderZone))
        patch.evening=mainWindow.draftEvening
        editorSaveError=false
        editorSaving=true
        editorSession.savingTaskId=editId
        const accepted=newInlineDraft ? taskWorkspace.createInlineTask(editTitle.text,editNotes.text,draftPlanningState,startDate.text,deadline.text,draftTodayFocus,patch) : taskWorkspace.saveTaskWithDetails(editId, editVersion, editTitle.text, editNotes.text,
                                     draftPlanningState,
                                     (draftDatesDirty || timingFields.timeDirty) ? startDate.text : originalStartOn, (draftDatesDirty || timingFields.timeDirty) ? deadline.text : originalEndOn, mainWindow.draftTodayFocus,patch)
        if(!accepted){editorSaving=false;if(taskWorkspace.errorText)editorSaveError=true;if(forceQuit)abortQuit()}
        return accepted
    }
    function dateDraftChanged(value) {
        if(!fillingDraft){draftDatesDirty=true;temporal.datesEdited=true;if(value)draftPlanningState="ACTIVE";draftTodayFocus=false;draftEvening=false}
        markDirty()
    }
    function moveTaskToNavigation(id,version,view) {
        navigateSafely(function(){
            const item=taskWorkspace.task(id)
            if(!item.taskId)return
            editor.close()
            pendingNavigationMove={taskId:id,rowVersion:item.rowVersion,view:view}
            if(view==="upcoming")datePicker.showFor(taskWorkspace.dateOffset(1),"upcoming")
            else commitNavigationMove("")
        })
    }
    function commitNavigationMove(date) {
        const move=pendingNavigationMove
        if(move.taskId)taskWorkspace.moveTaskToView(move.taskId,move.rowVersion,move.view,date)
        pendingNavigationMove=({})
    }
    function verifyTaskDetailLayout(sideBySide) {
        const start=startDateGroup.mapToItem(editorFields,0,0)
        const end=deadlineGroup.mapToItem(editorFields,0,0)
        // Endpoints use aligned desktop property rows at both widths.
        if(deadlineGroup.visible && start.y+startDateGroup.height>end.y-Theme.fieldGap+1)return "endpoint rows overlap"
        if(startDateGroup.verifyLayout()!=="PASS" || (deadlineGroup.visible && deadlineGroup.verifyLayout()!=="PASS"))return "endpoint property alignment"
        for(const field of [startDate,deadline,reminder]) {
            if(!field.visible)continue
            const at=field.mapToItem(editorFields,0,0)
            if(at.x<0 || at.x+field.width>editorFields.width+1)return "field clipped horizontally"
        }
        if(!editNotes.text && Theme.scale===1 && editNotes.height>44)return "empty notes reserve too much space"
        return "PASS"
    }
    function ensureEditorFocus(item) {
        if(!editor.visible || !item || editorManualScroll)return
        let ancestor=item
        while(ancestor && ancestor!==editorFields)ancestor=ancestor.parent
        if(!ancestor)return
        editorFocusTarget=item
        const flick=editorScroll
        if(!flick)return
        // Reveal a short note as one complete field. A retained scroll offset
        // from another field must not crop it after the body becomes shorter.
        if(item===editNotes && item.height>flick.height){ensureNotesCursor();return}
        const y=item.mapToItem(flick.contentItem,0,0).y
        const bottom=y+Math.min(item.height,flick.height/2)
        if(y<flick.contentY)flick.contentY=y
        else if(bottom>flick.contentY+flick.height)flick.contentY=bottom-flick.height+8
    }
    onActiveFocusItemChanged: {
        if(updateNoticeVisible && activeFocusItem && !updateNoticeOwnsFocus(activeFocusItem))updateReturnFocus=activeFocusItem
        editorManualScroll=false
        if(activeFocusItem)editorFocusTarget=activeFocusItem
        if(quickEditor.editing && activeFocusItem){quickManualScroll=false;quickFocusTarget=activeFocusItem;quickFocusDelay.restart()}
        editorFocusDelay.restart()
    }
    Timer {id: editorFocusDelay;interval: 16;onTriggered: mainWindow.ensureEditorFocus(mainWindow.editorFocusTarget)}
    // Nested layouts can move a focused child after their parent's height signal.
    // Observe the settled geometry after polish, without undoing manual scrolling.
    onAfterAnimating: {
        if(editor.visible && !inspectorExpanded)refreshInspectorSource()
        if(editor.visible)Qt.callLater(mainWindow.followEditorLayout)
        if(quickEditor.editing)Qt.callLater(mainWindow.followQuickLayout)
    }
    function followQuickLayout() {
        const item=quickFocusTarget
        if(!quickEditor.editing || !item)return
        let owner=item;while(owner && owner!==quickEditor)owner=owner.parent
        if(!owner)return
        revealQuick(item)
    }
    function followEditorLayout() {
        const item=activeFocusItem
        if(!editor.visible || !item || editorManualScroll)return
        let ancestor=item
        while(ancestor && ancestor!==editorFields)ancestor=ancestor.parent
        if(!ancestor)return
        const position=item.mapToItem(editorFields,0,0)
        const key=[position.y,item.height,editorScroll.width,editorScroll.height].join(":")
        if(item===editorFocusTarget && key===editorFocusLayoutKey)return
        editorFocusLayoutKey=key
        if(item===editNotes)ensureNotesCursor();else ensureEditorFocus(item)
    }
    function ensureNotesCursor() {
        if(!editor.visible || fillingDraft || editorManualScroll || !editNotes.activeFocus)return
        const flick=editorScroll
        if(!flick)return
        const position=editNotes.mapToItem(flick.contentItem,0,editNotes.cursorRectangle.y)
        const bottom=position.y+editNotes.cursorRectangle.height+8
        if(position.y<flick.contentY)flick.contentY=position.y
        else if(bottom>flick.contentY+flick.height)flick.contentY=bottom-flick.height
    }
    property string lastListView: "today"
    function changeView(view) {changeScope(view,false)}
    function changeScope(view, preservePresentation) {
        navigateSafely(function(){
            if(taskWorkspace.view!=="month" && taskWorkspace.view!=="week")lastListView=taskWorkspace.view
            if(taskContentVisible)viewportState.capture(taskWorkspace.scope)
            expandCategoryParent(view.substring(view.indexOf(":")+1))
            editor.close();toolPage="";clearTaskSelection()
            if(["day","week","month","year"].indexOf(view)<0 && view!==taskWorkspace.scope){search.clear();selectedTag="";selectedProject="";taskWorkspace.setTagFilter("");taskWorkspace.setProjectFilter("")}
            if(preservePresentation)taskWorkspace.setScope(view);else taskWorkspace.setView(view)
            if(view==="inbox" || viewCodes.indexOf(view)>=0){const nav=navigationScroll.contentItem as Flickable;if(nav)nav.contentY=nav.originY}
            Qt.callLater(function(){viewportState.restore(mainWindow.taskWorkspace.scope)})
        })
    }
    ListViewportState {id:viewportState;list:taskList;workspace:mainWindow.taskWorkspace}
    property var todayTarget: ({})
    function addToToday(id) {
        navigateSafely(function(){
            const item=taskWorkspace.task(id)
            if(!item.taskId)return
            todayTarget=item
            if(!item.schedule && item.startOn>taskWorkspace.dateOffset(0))confirmToday.open();else applyToday()
        })
    }
    function applyToday() {
        const item=taskWorkspace.task(todayTarget.taskId)
        if(item.taskId){editor.close();taskWorkspace.saveDetails(item.taskId,item.rowVersion,{planningState:"ACTIVE",todayFocus:true})}
    }
    function focusHeader(item) {
        const flick=headerScroll.contentItem as Flickable
        if(flick)flick.contentY=Math.max(0,Math.min(item.y-8,flick.contentHeight-flick.height))
        item.forceActiveFocus()
    }
    // Calendar writes share the editor's leave gate. Only our own successful
    // draft save may rebase the captured version; unrelated changes still use CAS.
    function moveCalendarTask(id,version,from,date,minute,edge) {
        const savedDraft=editingActive && editId===id && draftDirty
        navigateSafely(function(){editor.close();const expected=savedDraft ? taskWorkspace.task(id).rowVersion : version;if(minute>=0)taskWorkspace.moveTaskTime(id,expected,date,minute,edge);else taskWorkspace.moveTaskDate(id,expected,from,date,edge)})
    }
    function assignCalendarRange(id,version,range) {
        const savedDraft=editingActive && editId===id && draftDirty;
        navigateSafely(function(){editor.close();const expected=savedDraft ? taskWorkspace.task(id).rowVersion : version;taskWorkspace.saveDetails(id,expected,{schedule:Object.assign({allDay:false},range)})});
    }
    function changeCalendarTaskState(id,version,action) {
        const savedDraft=editingActive && editId===id && draftDirty
        navigateSafely(function(){editor.close();taskWorkspace.changeState(id,savedDraft ? taskWorkspace.task(id).rowVersion : version,action)})
    }
    function runCalendarTaskAction(id,action){mainWindow.navigateSafely(function(){const item=mainWindow.taskWorkspace.task(id);if(action==="delete")mainWindow.requestDeleteTask(id);else if(action==="pin")mainWindow.taskWorkspace.saveDetails(id,item.rowVersion,{pinned:!item.pinned});else if(action==="important")mainWindow.taskWorkspace.saveDetails(id,item.rowVersion,{important:!item.important});else if(action==="reminderClear")mainWindow.taskWorkspace.saveDetails(id,item.rowVersion,{remindAtUtc:"",reminderRepeat:"NONE"});else mainWindow.taskWorkspace.changeState(id,item.rowVersion,action)})}
    function newTask(view) {if(!view && calendarVisible){calendarPanel.requestNew();return}navigateSafely(function(){editor.close();toolPage="";if(view)changeView(view);else if(calendarVisible || ["logbook","completed","trash","cancelled"].indexOf(taskWorkspace.view)>=0)changeView("inbox");Qt.callLater(function(){focusHeader(newTitle)})})}
    function canNavigateByKey() {return !editor.visible && !toolModalOpen && !(activeFocusItem instanceof TextInput) && !(activeFocusItem instanceof TextEdit)}
    function changeTaskState(id,action) {
        if(action==="delete"){requestDeleteTask(id);return}
        navigateSafely(function(){
            const item=taskWorkspace.task(id)
            if(item.taskId){editor.close();taskWorkspace.changeState(id,item.rowVersion,action)}
        })
    }
    property var deleteTaskTarget: ({})
    function requestDeleteTask(id) {
        navigateSafely(function(){
            const item=taskWorkspace.task(id);if(!item.taskId)return
            if(taskWorkspace.subtaskChoices(id).length>0){deleteTaskTarget=item;deleteParentConfirm.open()}
            else {editor.close();taskWorkspace.changeState(item.taskId,item.rowVersion,"delete")}
        })
    }
    function assignTask(id,kind,parentId) {
        navigateSafely(function(){
            const item=taskWorkspace.task(id)
            if(item.taskId){editor.close();taskWorkspace.saveDetails(id,item.rowVersion,kind === "project" ? {projectId:parentId} : {areaId:parentId})}
        })
    }
    function setTaskEvening(id,evening) {
        navigateSafely(function(){
            const item=taskWorkspace.task(id)
            if(item.taskId){editor.close();taskWorkspace.saveDetails(id,item.rowVersion,{evening:evening})}
        })
    }
    function returnToContent() {
        navigateSafely(function(){toolPage="";Qt.callLater(function(){if(mainWindow.calendarVisible)calendarPanel.forceActiveFocus();else taskList.forceActiveFocus()})})
    }
    function activateToolPage(name) {
        editor.close();clearTaskSelection();toolPage=name
        if(name==="organization")organization.begin()
        Qt.callLater(function(){workspacePageHost.forceActiveFocus()})
    }
    function openTool(name) {
        if(toolPage===name)return
        navigateSafely(function(){
            if(name==="recurrence" || name==="schedules"){toolPage="";taskWorkspace.setView("repeating")}
            else if(["organization","notifications"].indexOf(name)>=0)activateToolPage(name)
            else if(name === "account"){editor.close();accountWindow.open()}
            else if(name === "settings"){editor.close();windowSettings.open()}
            else if(name === "data"){editor.close();dataTools.open()}
        })
    }
    function createLibrary(kind) {
        navigateSafely(function(){editor.close();catalogCreate.showForLibrary(kind)})
    }
    function createChildCategory(parentId){navigateSafely(function(){editor.close();catalogCreate.showChild(parentId)})}
    function expandCategoryParent(id){const item=taskWorkspace.categoryTree.find(value=>value.id===id);if(item && item.parentId)collapsedCategoryIds=collapsedCategoryIds.filter(value=>value!==item.parentId)}
    function showCatalogOptions(item,anchor,x,y){const point=anchor.mapToItem(mainWindow.contentItem,x,y);catalogContextItem=item;catalogContextAnchor=anchor;categoryContextMenu.x=point.x;categoryContextMenu.y=point.y;categoryContextMenu.open()}
    function catalogAction(action){const selected=catalogContextItem;navigateSafely(function(){const item=taskWorkspace.categoryTree.concat(taskWorkspace.catalogOf("tag")).find(value=>value.id===selected.id);if(!item)return;if(action==="archive")taskWorkspace.saveCatalog(Object.assign({},item,{archived:!item.archived,planningState:"ACTIVE",status:"OPEN"}));else if(action==="delete"){catalogContextItem=item;catalogDeleteConfirm.open()}else taskWorkspace.moveCatalog(item.kind,item.id,item.rowVersion,action==="up" ? -1 : 1)})}
    function manageCatalogItem(item,move){navigateSafely(function(){editor.close();const current=taskWorkspace.categoryTree.concat(taskWorkspace.catalogOf("tag")).find(value=>value.id===item.id);if(current){if(move){organization.choose(current);organization.showMove()}else catalogEdit.showFor(current,mainWindow.catalogContextAnchor || contentViewSwitch)}})}
    function manageCatalog(kind) {
        navigateSafely(function(){activateToolPage("organization");organization.showKind(kind)})
    }
    function editCurrentCatalog() {
        const item=taskWorkspace.catalog.find(entry=>taskWorkspace.view===entry.kind+":"+entry.id)
        if(item)manageCatalogItem(item,false)
    }
    function applicationCommand(action) {
        if(action==="settings"){openTool("settings");return}
        if(action==="data"){openTool("data");return}
        if(action==="quitForUpdate"){updateCloseIntent=true;forceQuit=true;close();return}
        if(action==="quit"){updateCloseIntent=false;forceQuit=true;close();return}
        if(calendarVisible && ["day","week","month","year","calendarToday","calendarNext","calendarPrevious","calendarGoTo","calendarEdit"].indexOf(action)>=0){calendarPanel.command(action);return}
        if(action==="new"){newTask("");return}
        if(action==="save"){if(editingActive && draftDirty){const id=editId;pendingAction=function(){loadEditor(id)};if(!saveEditor())pendingAction=null}return}
        if(action==="main"){showNormal();requestActivate();return}
        if(action==="sidebar"){taskWorkspace.setPreference("sidebarCollapsed",!taskWorkspace.preferences.sidebarCollapsed);return}
        if(action==="desktopCalendar"){taskWorkspace.setPreference("desktopCalendarVisible",true);return}
        if(action==="about" || action==="help"){helpPanel.open();return}
        if(action==="list"){changeView(taskWorkspace.scope);return}
        if(["day","week","month","year"].indexOf(action)>=0 && ["trash","logbook","completed","cancelled"].indexOf(taskWorkspace.scope)<0)changeView(action)
    }
    Dialog {id:helpPanel;objectName:"helpPanel";parent:mainWindow.contentItem;anchors.centerIn:parent;width:Math.min(480*Theme.scale,parent.width-32);title:qsTr("Daymark");modal:true;standardButtons:Dialog.Close
        contentItem:Label{wrapMode:Text.Wrap;text:qsTr("本地任务与时间安排\n\n点击标题快速编辑，信息按钮查看详情。离开编辑前自动保存；失败会保留输入。\n拖动任务可排序或安排到导航范围。日历的日/周查看具体时段，月看分布，年用于定位。\nEnter确认录入；Esc结束编辑；输入中的空格不会完成任务。")}
    }
    function currentViewTitle() {
        if(toolPage==="organization")return organization.archivedOnly ? qsTr("已归档分类") : qsTr("整理")
        if(taskWorkspace.view==="repeating")return qsTr("循环任务")
        if(toolPage==="notifications")return qsTr("提醒记录")
        const index=viewCodes.indexOf(taskWorkspace.view)
        if(index>=0)return viewNames[index]
        if(taskWorkspace.view==="inbox")return qsTr("收集箱")
        if(taskWorkspace.view==="trash")return qsTr("最近删除")
        if(taskWorkspace.view==="upcoming")return qsTr("计划")
        if(taskWorkspace.view==="anytime")return qsTr("全部")
        if(taskWorkspace.view==="cancelled")return qsTr("已取消")
        if(taskWorkspace.view==="logbook")return qsTr("完成")
        if(calendarVisible){const scope=taskWorkspace.scope;const index=viewCodes.indexOf(scope);let name=index>=0 ? viewNames[index] : scope==="inbox" ? qsTr("收集箱") : qsTr("全部");for(const item of taskWorkspace.catalog)if(scope.endsWith(":"+item.id))name=item.title;return name+qsTr(" · 日历")}
        for(const item of taskWorkspace.catalog)if(taskWorkspace.view.endsWith(":"+item.id))return item.kind==="tag" ? qsTr("标签 · %1").arg(item.title) : item.title
        return qsTr("任务")
    }
    function verifyPageRhythm() {
        const gap=Theme.pageRegionGap
        if(!taskContentVisible || !headerScroll.visible || !taskList.visible)return "list regions missing"
        const headingBottom=pageToolbar.mapToItem(mainWindow.contentItem,0,pageToolbar.height).y
        const entryTop=headerScroll.mapToItem(mainWindow.contentItem,0,0).y
        const entryBottom=headerScroll.mapToItem(mainWindow.contentItem,0,headerScroll.height).y
        const listTop=taskList.mapToItem(mainWindow.contentItem,0,0).y
        if(Math.abs(entryTop-headingBottom-gap)>1 || Math.abs(listTop-entryBottom-gap)>1)return "page region gaps: "+JSON.stringify({heading:entryTop-headingBottom,list:listTop-entryBottom,expected:gap})
        if(gap<pageTitleLabel.font.pixelSize/2)return "display type lacks proportional space"
        if(Math.abs(pageTitleLabel.mapToItem(mainWindow.contentItem,0,0).x-headerScroll.mapToItem(mainWindow.contentItem,0,0).x)>1)return "heading and entry axes differ"
        return "PASS"
    }
    function verifySidebarFooter() {
        const collapsed=taskWorkspace.preferences.sidebarCollapsed
        const controls=collapsed ? [collapsedSettings,collapsedTrash,accountCompactEntry] : [footerSettings,footerTrash,accountEntry]
        const top=sidebarFooter.mapToItem(mainWindow.contentItem,0,0).y
        let center=-1
        for(let i=0;i<controls.length;i++){
            const button=controls[i],point=button.mapToItem(mainWindow.contentItem,0,0)
            if(!button.visible || button.width<32 || button.height<32 || point.x<0 || point.x+button.width>sidebarWidth+1 || point.y<top || point.y+button.height>height-3)return "footer control outside its fixed slot "+i+" "+JSON.stringify({visible:button.visible,x:point.x,y:point.y,w:button.width,h:button.height,footerTop:top,footerWidth:sidebarFooter.width,sidebar:sidebarWidth,windowHeight:height})
            if(!collapsed){const y=point.y+button.height/2;if(center>=0 && Math.abs(center-y)>1)return "footer controls are not vertically aligned";center=y}
        }
        if(!collapsed && accountEntry.text===qsTr("登录") && accountEntry.textTruncated)return "login text clipped"
        return "PASS"
    }
    function verifyWorkspacePage() {
        const page=toolPage==="organization" ? organization : notifications
        if(!toolPageVisible || !page.visible || !workspacePageHost.visible)return "page is not visible"
        if(toolModalOpen || taskList.visible || headerScroll.visible || calendarPanel.visible)return "navigation leaked a modal or task surface"
        let owner=page.parent;while(owner && owner!==workspacePageHost)owner=owner.parent
        if(!owner)return "page is outside the content host"
        const position=page.mapToItem(mainWindow.contentItem,0,0)
        if(page.width<1 || page.height<96 || position.x<sidebarWidth-1 || position.x+page.width>width+1 || position.y+page.height>height+1)return "page clipped: "+JSON.stringify({page: toolPage,x: position.x,y: position.y,width: page.width,height: page.height,windowWidth: width,windowHeight: height,sidebarWidth: sidebarWidth})
        const footer=page.footer
        if(footer && footer.visible){const bottom=footer.mapToItem(mainWindow.contentItem,0,footer.height);if(bottom.y>height+1 || footer.width>page.width+1)return "page actions clipped"}
        return "PASS"
    }
    function showVerificationPage(page,taskId) {
        toolPage="";organization.dirty=false;editor.close();windowSettings.close();dataTools.close();datePicker.close();styleGallery.close()
        if(page === "details")openEditor(taskId)
        else if(page === "organization")activateToolPage("organization")
        else if(page === "recurrence")taskWorkspace.setView("repeating")
        else if(page === "settings")windowSettings.open()
        else if(page === "data")dataTools.open()
        else if(page === "date")datePicker.showFor(taskWorkspace.dateOffset(0),"start")
        else if(page === "editor")openEditor(taskId)
        else if(page === "batch"){batchDialog.selection=[taskWorkspace.task(taskId)];batchDialog.open()}
        else if(page === "style")styleGallery.open()
        else if(page === "event")calendarPanel.openEvent(taskId)
        else taskWorkspace.setView(page)
    }

    Shortcut {sequence: "Escape";enabled: (mainWindow.toolPage==="notifications" || mainWindow.toolPage==="schedules") && !mainWindow.toolModalOpen;onActivated: mainWindow.returnToContent()}
    Shortcut { sequences: [StandardKey.New];enabled: !mainWindow.toolModalOpen;onActivated: mainWindow.newTask("") }
    Shortcut {sequence: "Ctrl+1";enabled: mainWindow.canNavigateByKey();onActivated: mainWindow.calendarVisible ? calendarPanel.setScale("day") : mainWindow.changeView("today")}
    Shortcut {sequence: "Ctrl+2";enabled: mainWindow.canNavigateByKey();onActivated: mainWindow.calendarVisible ? calendarPanel.setScale("week") : mainWindow.changeView("scheduled")}
    Shortcut {sequence: "Ctrl+3";enabled: mainWindow.canNavigateByKey();onActivated: mainWindow.calendarVisible ? calendarPanel.setScale("month") : mainWindow.changeView("all")}
    Shortcut {sequence: "Ctrl+4";enabled: mainWindow.canNavigateByKey();onActivated: mainWindow.calendarVisible ? calendarPanel.setScale("year") : mainWindow.changeView("important")}
    Shortcut {sequence: "Ctrl+5";enabled: mainWindow.canNavigateByKey();onActivated: mainWindow.changeView("completed")}
    Shortcut {sequence:"Ctrl+Shift+F";enabled:mainWindow.canToggleImportant();onActivated:mainWindow.toggleImportant()}
    Shortcut {sequences:Qt.platform.os==="osx" ? ["Backspace",StandardKey.Delete] : [StandardKey.Delete];enabled:mainWindow.taskContentVisible && mainWindow.taskWorkspace.view!=="trash" && mainWindow.batchSelection.length>0 && !mainWindow.editingActive && !mainWindow.toolModalOpen && !(mainWindow.activeFocusItem instanceof TextInput) && !(mainWindow.activeFocusItem instanceof TextEdit);onActivated:mainWindow.openBatchAction(5)}
    Shortcut {sequences: [StandardKey.Preferences];enabled: !mainWindow.toolModalOpen || mainWindow.editingActive;onActivated: mainWindow.openTool("settings")}
    Shortcut {sequence: "Ctrl+6";enabled: mainWindow.canNavigateByKey();onActivated: mainWindow.changeView("month")}
    Shortcut { sequences: [StandardKey.Find];enabled: !mainWindow.toolModalOpen && mainWindow.taskContentVisible;onActivated: { if (!editor.visible || mainWindow.detailDocked) {mainWindow.searchExpanded=true;Qt.callLater(function(){mainWindow.focusHeader(search)})} } }
    Shortcut {sequences:[StandardKey.Save];enabled:editor.visible && !mainWindow.editorSaving;onActivated:{const id=mainWindow.editId;const tab=mainWindow.editorTab;const y=editorScroll.contentY;const caret=editNotes.cursorPosition;mainWindow.pendingAction=function(){mainWindow.fillEditor(id);mainWindow.editorTab=tab;Qt.callLater(function(){editorScroll.contentY=y;editNotes.cursorPosition=caret})};if(!mainWindow.saveEditor())mainWindow.pendingAction=null}}
    Shortcut {sequence:"Escape";enabled:editor.visible && inspectorPicker.active;onActivated:inspectorPicker.close()}
    Shortcut { sequence: "Escape";enabled: editor.visible && !inspectorDrag.pressed && !temporal.pickerOpen && !inspectorPicker.active && !taskHistoryDialog.visible && !editorMenu.visible && !extraFields.parentPickerVisible && !extraFields.tagPickerVisible && !catalogCreate.visible && !leaveDialog.visible && !datePicker.visible;onActivated: {if(temporal.opened)temporal.finish(false);else mainWindow.returnFromDetails()} }

    RowLayout {
        anchors.fill: parent
        spacing: 0
        Rectangle {
            Layout.preferredWidth: mainWindow.sidebarWidth
            Layout.maximumWidth: mainWindow.sidebarWidth
            Layout.fillHeight: true
            color: Theme.sidebar
            ColumnLayout {
                anchors.fill: parent;spacing: 0

            Item {visible: mainWindow.taskWorkspace.preferences.sidebarCollapsed;Layout.fillWidth: true;Layout.fillHeight: true}
            ScrollView {
                id: navigationScroll
                visible: !mainWindow.taskWorkspace.preferences.sidebarCollapsed
                objectName: "navigationScroll"
                Layout.fillWidth: true;Layout.fillHeight: true
                padding: 10;topPadding:4;bottomPadding:4
                clip: true
            ColumnLayout {
                width: navigationScroll.availableWidth
                height: implicitHeight
                spacing: 2
                NavSection {
                    objectName: "sidebarTasks";title: qsTr("任务");Layout.topMargin:0
                    expanded: mainWindow.taskWorkspace.preferences.sidebarTasksExpanded
                    containsSelection: !mainWindow.toolPageVisible && (mainWindow.taskWorkspace.view==="inbox" || mainWindow.viewCodes.indexOf(mainWindow.taskWorkspace.view)>=0)
                    onExpansionRequested: function(value){mainWindow.taskWorkspace.setPreference("sidebarTasksExpanded",value)}
                GridLayout {
                    objectName:"smartNavigationGrid";Layout.fillWidth:true;columns:Theme.scale>=1.5 ? 1 : 2;columnSpacing:6;rowSpacing:6
                    Repeater {
                        model: [qsTr("收集箱")].concat(mainWindow.viewNames)
                        SmartViewTile {
                            required property int index
                            required property string modelData
                            readonly property string viewCode: index===0 ? "inbox" : mainWindow.viewCodes[index-1]
                            objectName: "navigation-"+viewCode
                            Layout.fillWidth: true;Layout.preferredWidth: 1
                            text: modelData;selected: !mainWindow.toolPageVisible && (mainWindow.taskWorkspace.scope===viewCode || (viewCode==="completed" && mainWindow.taskWorkspace.scope==="cancelled"))
                            symbol: ["inbox","today","calendar","list","flag","logbook"][index]
                            tint: Theme.smartBadgeColors[viewCode] || Theme.accent
                            count: mainWindow.taskWorkspace.viewCounts[viewCode] || 0
                            acceptsTaskDrop: viewCode!=="all" && mainWindow.taskWorkspace.ready && !mainWindow.taskWorkspace.busy
                            onTaskDropped: function(taskId,version){mainWindow.moveTaskToNavigation(taskId,version,viewCode==="scheduled" ? "upcoming" : viewCode==="completed" ? "logbook" : viewCode)}
                            onClicked: mainWindow.changeScope(viewCode,true)
                        }
                    }
                }
                }
                NavSection {
                    id: categorySection
                    objectName: "sidebarLibrary";title: qsTr("分类")
                    onOptionsRequested: {const at=categorySection.mapToItem(mainWindow.contentItem,8,28);categorySectionMenu.x=at.x;categorySectionMenu.y=at.y;categorySectionMenu.open()}
                    DS.Menu {id: categorySectionMenu;parent: Overlay.overlay;MenuItem {text: qsTr("新建分类…");onTriggered: mainWindow.createLibrary("project")} DS.MenuSeparator {} MenuItem {objectName: "showArchivedCategories";text: qsTr("已归档分类…");onTriggered: {mainWindow.manageCatalog("project");organization.archivedOnly=true}}}
                    expanded: mainWindow.taskWorkspace.preferences.sidebarLibraryExpanded
                    containsSelection: (mainWindow.toolPage==="organization" && organization.filterKind!=="tag") || (!mainWindow.toolPageVisible && (mainWindow.taskWorkspace.view.startsWith("area:") || mainWindow.taskWorkspace.view.startsWith("project:")))
                    showActions: true
                    actionsSelected: mainWindow.toolPage==="organization" && organization.filterKind!=="tag"
                    createDescription: qsTr("新建一级分类");manageDescription: qsTr("管理分类")
                    onCreateRequested: mainWindow.createLibrary("project")
                    onManageRequested: mainWindow.manageCatalog("project")
                    DS.Menu {
                        id: libraryCreateMenu
                        MenuItem {objectName: "createSidebarProject";text: qsTr("新建分类…");onTriggered: mainWindow.createLibrary("project")}
                    }
                    DS.Menu {id: libraryMenu;MenuItem {objectName: "manageLibrary";text: qsTr("管理分类");onTriggered: mainWindow.manageCatalog("project")}}
                    onExpansionRequested: function(value){mainWindow.taskWorkspace.setPreference("sidebarLibraryExpanded",value)}
                ColumnLayout {
                    Layout.fillWidth: true;spacing:0
                        Repeater {
                            model: mainWindow.taskWorkspace.navigationCatalog
                            NavRow {
                                id: categoryNavRow
                                required property var modelData
                                objectName: "categoryNav-"+modelData.id
                                visible: !modelData.parentId || mainWindow.collapsedCategoryIds.indexOf(modelData.parentId)<0
                                leftPadding: 4+modelData.depth*16
                                canDragCatalog: modelData.kind==="project" && mainWindow.taskWorkspace.ready && !mainWindow.taskWorkspace.busy
                                catalogId: modelData.id;catalogVersion: modelData.rowVersion;catalogParentId: modelData.parentId
                                catalogDragLayer: mainWindow.contentItem
                                onCatalogDragChanged: function(active){mainWindow.catalogDragActive=active;mainWindow.draggedCatalogRow=active ? categoryNavRow : null}
                                onCatalogDropped: function(sourceId,sourceVersion,placement){const targetId=modelData.id,targetVersion=modelData.rowVersion;mainWindow.navigateSafely(function(){mainWindow.taskWorkspace.dropCategory(sourceId,sourceVersion,targetId,targetVersion,placement)})}
                                showBranchSlot: true
                                hasChildren: modelData.childCount>0
                                branchExpanded: mainWindow.collapsedCategoryIds.indexOf(modelData.id)<0
                                ancestorSelected: !mainWindow.toolPageVisible && mainWindow.taskWorkspace.categoryTree.some(item=>item.parentId===modelData.id && mainWindow.taskWorkspace.view===item.kind+":"+item.id)
                                detailsText: modelData.path
                                suppressCatalogTooltips: mainWindow.catalogDragActive || !!(navigationScroll.contentItem as Flickable)?.moving
                                showCatalogActions: true
                                onExpansionRequested: function(value){mainWindow.collapsedCategoryIds=value ? mainWindow.collapsedCategoryIds.filter(id=>id!==modelData.id) : mainWindow.collapsedCategoryIds.concat([modelData.id])}
                                onOptionsRequested: function(x,y){mainWindow.showCatalogOptions(modelData,categoryNavRow,x,y)}
                                Layout.fillWidth: true
                                text: modelData.title
                                iconBadge: false
                                categoryMarker: modelData.colorKey && modelData.colorKey !== "neutral" ? Theme.catalogColor(modelData.colorKey) : "transparent"
                                selected: !mainWindow.toolPageVisible && mainWindow.taskWorkspace.scope === modelData.kind+":"+modelData.id
                                acceptsTaskDrop: modelData.kind === "project" || modelData.kind === "area"
                                onTaskDropped: function(taskId,version) {mainWindow.assignTask(taskId,modelData.kind,modelData.id)}
                                onClicked: mainWindow.changeScope(modelData.kind+":"+modelData.id,true)
                            }
                        }
                }
                }
                NavSection {
                    id: tagSection
                    objectName: "sidebarTags";title: qsTr("标签")
                    onOptionsRequested: {const at=tagSection.mapToItem(mainWindow.contentItem,8,28);tagSectionMenu.x=at.x;tagSectionMenu.y=at.y;tagSectionMenu.open()}
                    DS.Menu {id: tagSectionMenu;parent: Overlay.overlay;MenuItem {text: qsTr("新建标签…");onTriggered: mainWindow.createLibrary("tag")}}
                    expanded: mainWindow.taskWorkspace.preferences.sidebarTagsExpanded
                    containsSelection: (mainWindow.toolPage==="organization" && organization.filterKind==="tag") || (!mainWindow.toolPageVisible && mainWindow.taskWorkspace.view.startsWith("tag:"))
                    onExpansionRequested: function(value){mainWindow.taskWorkspace.setPreference("sidebarTagsExpanded",value)}
                    showActions: true;createDescription: qsTr("新建标签");manageDescription: qsTr("管理标签")
                    actionsSelected: mainWindow.toolPage==="organization" && organization.filterKind==="tag"
                    onCreateRequested: mainWindow.createLibrary("tag")
                    onManageRequested: mainWindow.manageCatalog("tag")
                    Repeater {
                        model: mainWindow.taskWorkspace.catalog.filter(item=>item.kind==="tag")
                        NavRow {id: tagNavRow;required property var modelData;objectName: "tagNav-"+modelData.id;iconBadge: false;showBranchSlot: true;showCatalogActions: true;onOptionsRequested: function(x,y){mainWindow.showCatalogOptions(modelData,tagNavRow,x,y)} Layout.fillWidth: true;text: modelData.title;symbol: "tag";symbolColor: Theme.catalogColor(modelData.colorKey);selected: !mainWindow.toolPageVisible && mainWindow.taskWorkspace.scope==="tag:"+modelData.id;onClicked: mainWindow.changeScope("tag:"+modelData.id,true)}
                    }
                }
            }
            }
            ColumnLayout {
                id:sidebarFooter
                objectName: "sidebarFooter"
                Layout.fillWidth: true;Layout.margins: mainWindow.taskWorkspace.preferences.sidebarCollapsed ? 4 : 10;spacing: 2
                Rectangle {Layout.fillWidth: true;implicitHeight: 1;color: Theme.separator;Layout.bottomMargin: 6}
                RowLayout {
                    visible:!mainWindow.taskWorkspace.preferences.sidebarCollapsed
                    Layout.fillWidth: true;spacing: 4
                    WidgetAction {id:footerSettings;objectName:"settingsAndTools";Layout.alignment:Qt.AlignVCenter;symbol:"settings";description:qsTr("设置");onClicked:mainWindow.openTool("settings")}
                    WidgetAction {id:footerTrash;objectName:"navigation-trash";Layout.alignment:Qt.AlignVCenter;symbol:"trash";description:qsTr("最近删除，%1 项").arg(mainWindow.taskWorkspace.viewCounts.trash || 0);checked:!mainWindow.toolPageVisible && mainWindow.taskWorkspace.view==="trash";Accessible.checkable:true;Accessible.checked:checked;onClicked:mainWindow.changeView("trash")}
                    ActionButton {
                        id:accountEntry;objectName:"accountEntry"
                        Layout.fillWidth:true;Layout.minimumWidth:0;Layout.preferredWidth:1;Layout.alignment:Qt.AlignVCenter
                        symbol:"account";text:mainWindow.accountEntryText;contentAlignment:Qt.AlignLeft
                        leftPadding:6;rightPadding:6
                        palette.buttonText:accountWindow.visible ? Theme.accent : Theme.secondary
                        onClicked:mainWindow.openTool("account")
                        Accessible.description:qsTr("打开账号与同步")
                    }
                }
                WidgetAction {id:collapsedSettings;objectName:"settingsCollapsedEntry";visible:mainWindow.taskWorkspace.preferences.sidebarCollapsed;Layout.alignment:Qt.AlignHCenter;symbol:"settings";description:qsTr("设置");onClicked:mainWindow.openTool("settings")}
                WidgetAction {id:collapsedTrash;objectName:"trashCollapsedEntry";visible:mainWindow.taskWorkspace.preferences.sidebarCollapsed;Layout.alignment:Qt.AlignHCenter;symbol:"trash";description:footerTrash.description;checked:footerTrash.checked;Accessible.checkable:true;Accessible.checked:checked;onClicked:mainWindow.changeView("trash")}
                WidgetAction {id:accountCompactEntry;objectName:"accountCollapsedEntry";visible:mainWindow.taskWorkspace.preferences.sidebarCollapsed;Layout.alignment:Qt.AlignHCenter;symbol:"account";description:mainWindow.accountEntryText;Accessible.description:qsTr("打开账号与同步");onClicked:mainWindow.openTool("account")}
            }
            }
        }
        ColumnLayout {
            objectName: "taskContent"
            visible: true
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: Theme.pagePadding
            Layout.topMargin: Math.max(0,Theme.pageRegionGap-(integratedHeader.height-pageToolbar.height)/2)
            Layout.rightMargin: mainWindow.detailDocked ? mainWindow.detailWidth+Theme.pagePadding+16 : Theme.pagePadding
            spacing: Theme.pageRegionGap

            ScrollView {
                id: headerScroll
                objectName: "taskHeaderViewport"
                visible: mainWindow.taskContentVisible
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(taskHeader.implicitHeight,mainWindow.contentItem.height*0.45)
                clip: true
                ColumnLayout {
                id: taskHeader
                width: headerScroll.availableWidth
                spacing: 8
            TextField {
                id: search
                objectName: "taskSearch"
                visible: mainWindow.taskContentVisible && (mainWindow.searchExpanded || text.length>0)
                Layout.fillWidth: true
                placeholderText: qsTr("搜索任务与备注…")
                Accessible.name: qsTr("搜索任务和备注")
                background: DS.FieldSurface {quietOutline:true;focused:search.activeFocus;enabledField:search.enabled}
                onTextChanged: {mainWindow.clearTaskSelection();viewportState.searchChanged(text);mainWindow.taskWorkspace.setSearch(text)}
                Keys.onEscapePressed: {clear();mainWindow.searchExpanded=false;taskList.forceActiveFocus()}
                selectByMouse: true
            }
            ColumnLayout {
                Layout.fillWidth: true
                visible: mainWindow.taskContentVisible && (mainWindow.filtersExpanded || mainWindow.selectedTag.length>0 || mainWindow.selectedProject.length>0)
                RowLayout {
                Layout.fillWidth: true
                visible: mainWindow.filtersExpanded || !!mainWindow.selectedTag || !!mainWindow.selectedProject
                ComboBox {
                    id: tagFilter
                    objectName: "taskTagFilter"
                    property var tags: mainWindow.taskWorkspace.catalog.filter(item=>item.kind==="tag")
                    Layout.fillWidth: true
                    model: [qsTr("全部标签")].concat(tags.map(item=>item.title))
                    currentIndex: Math.max(0,tags.findIndex(item=>item.id===mainWindow.selectedTag)+1)
                    onActivated: function(index) {mainWindow.selectedTag=index===0 ? "" : tags[index-1].id;mainWindow.taskWorkspace.setTagFilter(mainWindow.selectedTag)}
                }
                ComboBox {
                    id: projectFilter
                    objectName: "taskCategoryFilter"
                    property var projects: mainWindow.taskWorkspace.categoryTree.filter(item=>!item.hidden || ["completed","cancelled","logbook","trash"].indexOf(mainWindow.taskWorkspace.view)>=0)
                    Layout.fillWidth: true
                    model: [qsTr("全部分类")].concat(projects.map(item=>item.path))
                    currentIndex: Math.max(0,projects.findIndex(item=>item.id===mainWindow.selectedProject)+1)
                    onActivated: function(index) {mainWindow.selectedProject=index===0 ? "" : projects[index-1].id;mainWindow.taskWorkspace.setProjectFilter(mainWindow.selectedProject)}
                }
                WidgetAction {symbol: "filterClear";description: qsTr("清除标签和分类筛选");enabled: !!mainWindow.selectedTag || !!mainWindow.selectedProject;onClicked: {mainWindow.selectedTag="";mainWindow.selectedProject="";mainWindow.taskWorkspace.setTagFilter("");mainWindow.taskWorkspace.setProjectFilter("")}}
                }
            }
            RowLayout {
                Layout.fillWidth: true
                visible: !mainWindow.editingActive && (mainWindow.taskWorkspace.errorText.length > 0 || mainWindow.taskWorkspace.infoText.length > 0)
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: mainWindow.taskWorkspace.errorText || mainWindow.taskWorkspace.infoText
                    color: mainWindow.taskWorkspace.errorText.length > 0 ? Theme.danger : Theme.success
                }
                WidgetAction {symbol: "close";description: qsTr("关闭提示"); onClicked: mainWindow.taskWorkspace.clearError() }
            }
            RowLayout {
                Layout.fillWidth: true
                enabled: mainWindow.taskWorkspace.ready && (!mainWindow.taskWorkspace.busy || mainWindow.taskWorkspace.backgroundBusy) && mainWindow.taskWorkspace.view !== "logbook"
                visible: mainWindow.taskContentVisible && ["completed","trash","logbook","cancelled"].indexOf(mainWindow.taskWorkspace.view)<0
                TextField {
                    id: newTitle
                    objectName: "newTaskTitle"
                    Layout.fillWidth: true
                    placeholderText: mainWindow.taskWorkspace.view === "upcoming" || mainWindow.taskWorkspace.view === "scheduled" ? qsTr("新增任务（默认安排明天）") : qsTr("输入任务标题，Enter 添加")
                    selectByMouse: true
                    background: DS.FieldSurface {quietOutline:true;focused:newTitle.activeFocus;enabledField:newTitle.enabled}
                    onAccepted: if(!inputMethodComposing)mainWindow.taskWorkspace.createTask(text,mainTimePreview.ignored,mainTimePreview.overrides)
                    Keys.onEscapePressed: taskList.forceActiveFocus()
                }
                WidgetAction {objectName: "quickAddTask";symbol: "plus";description: qsTr("添加任务");enabled: !mainWindow.taskWorkspace.busy && newTitle.text.trim().length>0;onClicked: if(!newTitle.inputMethodComposing)mainWindow.taskWorkspace.createTask(newTitle.text,mainTimePreview.ignored,mainTimePreview.overrides) }
            }
            InputTimePreview {
                id:mainTimePreview;objectName:"mainInputTimePreview";objectPrefix:"mainInput"
                workspace:mainWindow.taskWorkspace;rawText:newTitle.text;composing:newTitle.inputMethodComposing
                enabled:!mainWindow.taskWorkspace.busy
                visible:mainWindow.taskContentVisible && ["completed","trash","logbook","cancelled"].indexOf(mainWindow.taskWorkspace.view)<0 && rawText.trim().length>0 && !composing && summary.length>0
            }
            RowLayout {
                visible:mainWindow.addedTaskId.length>0
                Layout.fillWidth:true
                Label {
                    Layout.fillWidth:true;wrapMode:Text.Wrap
                    text:qsTr("任务已添加，当前筛选未包含这条任务。")
                    font.pixelSize:Theme.captionSize;color:Theme.secondary
                    Accessible.role:Accessible.AlertMessage
                }
                Button {
                    text:qsTr("查看");flat:true
                    onClicked:{
                        const id=mainWindow.addedTaskId
                        mainWindow.navigateSafely(function(){mainWindow.openEditor(id)})
                        mainWindow.addedTaskId=""
                    }
                }
            }
            Label {
                visible: mainWindow.taskContentVisible && mainWindow.taskWorkspace.view==="someday" && mainWindow.taskWorkspace.tasks.count>0
                text: qsTr("日期已暂停；移到随时可做后恢复。")
                color: Theme.secondary
                font.pixelSize: Theme.captionSize
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }
            Flow {
                Layout.fillWidth: true
                spacing: 8
                visible: mainWindow.taskContentVisible && (mainWindow.batchMode || mainWindow.taskWorkspace.view==="logbook")
                Button {visible: mainWindow.batchMode;text: qsTr("退出多选");onClicked: mainWindow.clearTaskSelection()}
                Label {visible: mainWindow.batchMode;text: qsTr("已选 %1 项").arg(mainWindow.batchSelection.length);color: Theme.secondary}
                ActionButton {objectName:"batchRestoreTasks";symbol:"undo";visible:mainWindow.batchMode && mainWindow.taskWorkspace.view==="trash";text:qsTr("恢复所选任务…");enabled:mainWindow.batchSelection.length>0 && !mainWindow.taskWorkspace.busy;onClicked:mainWindow.openBatchAction(6)}
                ActionButton {objectName:"batchPurgeTasks";symbol:"trash";visible:mainWindow.batchMode && mainWindow.taskWorkspace.view==="trash";text:qsTr("彻底删除…");palette.buttonText:Theme.danger;enabled:mainWindow.batchSelection.length>0 && !mainWindow.taskWorkspace.busy;onClicked:purgeConfirm.showSelection()}
                ActionButton {symbol: "check";visible: mainWindow.batchMode && mainWindow.selectionHasStatus("OPEN");text: qsTr("完成");onClicked: mainWindow.openBatchAction(0)}
                ActionButton {symbol: "undo";visible: mainWindow.batchMode && mainWindow.selectionHasStatus("COMPLETED");text: qsTr("重新打开");onClicked: mainWindow.openBatchAction(4)}
                ActionButton {symbol: "folder";visible: mainWindow.batchMode && mainWindow.taskWorkspace.view!=="trash";text: qsTr("分类");enabled: mainWindow.batchSelection.length>0;onClicked: mainWindow.openBatchAction(1)}
                ActionButton {symbol: "calendar";visible: mainWindow.batchMode && mainWindow.selectionHasStatus("OPEN");text: qsTr("日期");onClicked: mainWindow.openBatchAction(2)}
                ActionButton {symbol: "tag";visible: mainWindow.batchMode && mainWindow.taskWorkspace.view!=="trash";text: qsTr("替换标签");enabled: mainWindow.batchSelection.length>0;onClicked: mainWindow.openBatchAction(3)}
                ActionButton {objectName:"batchDeleteTasks";symbol:"trash";visible:mainWindow.batchMode && mainWindow.taskWorkspace.view!=="trash";text:qsTr("删除");palette.buttonText:Theme.danger;enabled:mainWindow.batchSelection.length>0;onClicked:mainWindow.openBatchAction(5)}
                ComboBox {visible: mainWindow.taskWorkspace.view==="logbook";model: [qsTr("全部历史"),qsTr("近7天"),qsTr("近30天")];onActivated: mainWindow.taskWorkspace.historyDays=[0,7,30][currentIndex]}
            }
                }
            }
            Item {
                id: workspacePageHost
                objectName: "workspacePageHost"
                visible: mainWindow.toolPageVisible
                Layout.fillWidth: true;Layout.fillHeight: true
                ColumnLayout {
                    anchors.fill: parent;spacing: Theme.fieldGap
                    OrganizationPage {id: organization;navigationMenuOpen: mainWindow.transientMenuOpen;Layout.fillWidth: true;Layout.fillHeight: true;visible: mainWindow.toolPage==="organization";workspace: mainWindow.taskWorkspace;onCreateRequested: function(kind,parentId){catalogCreate.showForManagement(kind,parentId)};onOptionsRequested: function(item,anchor,x,y){mainWindow.showCatalogOptions(item,anchor,x,y)};onCategoryMoved: function(id){mainWindow.expandCategoryParent(id)};onBackRequested: mainWindow.returnToContent()}
                    ReminderPage {id: notifications;Layout.fillWidth: true;Layout.fillHeight: true;visible: mainWindow.toolPage==="notifications";workspace: mainWindow.taskWorkspace;onBackRequested: mainWindow.returnToContent();onOpenTask: function(id){mainWindow.openEditor(id)};onOpenEvent: function(id){calendarPanel.inspectEvent(id,"")}}
                }
            }
            CalendarPanel {
                id: calendarPanel
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: mainWindow.calendarVisible
                workspace: mainWindow.taskWorkspace
                filterIdentity: mainWindow.selectedTag+"/"+mainWindow.selectedProject+"/"+search.text
                editingBlocked: mainWindow.editingActive || mainWindow.toolModalOpen
                onDesktopRequested: mainWindow.taskWorkspace.setPreference("desktopCalendarVisible",true)
                onOpenTask: function(taskId) {mainWindow.openEditor(taskId)}
                onTaskAction: function(id,action){mainWindow.runCalendarTaskAction(id,action)}
                onScaleRequested:function(scale){mainWindow.changeView(scale)}
                onTimeMoveRequested:function(id,version,date,minute,edge){mainWindow.moveCalendarTask(id,version,"",date,minute,edge)}
                onTimeRangeRequested:function(id,version,range){mainWindow.assignCalendarRange(id,version,range)}
                onDateMoveRequested:function(id,version,from,date,edge){mainWindow.moveCalendarTask(id,version,from,date,-1,edge)}
                onCreationRequested:function(date,minute,duration,anchor){mainWindow.navigateSafely(function(){editor.close();calendarPanel.beginCreate(date,minute,duration,anchor)})}
                onStepRequested:function(offset){mainWindow.navigateSafely(function(){editor.close();mainWindow.taskWorkspace.stepCalendar(offset);calendarPanel.finishDateSelection(mainWindow.taskWorkspace.calendarDate)})}
                onDateRequested:function(date){mainWindow.navigateSafely(function(){editor.close();mainWindow.taskWorkspace.selectCalendarDate(date);calendarPanel.finishDateSelection(date)})}
                onPresentationRequested:function(date,scale){mainWindow.navigateSafely(function(){editor.close();mainWindow.taskWorkspace.selectCalendarDate(date);mainWindow.changeView(scale);calendarPanel.finishDateSelection(date)})}

                onCompleteTask: function(id,version,action) {if(action==="delete")mainWindow.requestDeleteTask(id);else mainWindow.changeCalendarTaskState(id,version,action)}
            }
            ListView {
                // Avoid background row incubation across model resets on Qt 6.10.2.
                cacheBuffer: 0
                DS.ScrollPhysics {target: taskList;keyboardNavigationEnabled: !quickEditor.editing && !mainWindow.draggedTaskRow}
                id: taskList
                objectName: "taskList"
                visible: mainWindow.taskContentVisible
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                Layout.minimumHeight: visible ? 96 : 0
                spacing: 2
                focus: true
                highlightFollowsCurrentItem: !quickEditor.editing && !mainWindow.draggedTaskRow
                footer:Item {
                    width:taskList.width-Theme.scrollGutter
                    height:mainWindow.newInlineDraft && quickEditor.editing ? quickEditor.implicitHeight+4 : 0
                    visible:height>0
                }
                onContentHeightChanged: if(quickEditor.editing && !mainWindow.quickManualScroll)quickFocusDelay.restart()
                onHeightChanged: if(quickEditor.editing && !mainWindow.quickManualScroll)quickFocusDelay.restart()
                onMovementStarted: mainWindow.quickManualScroll=true
                WheelHandler {
                    target: null
                    blocking: false
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    onWheel: function(event){mainWindow.quickManualScroll=true;event.accepted=false}
                }
                MouseArea {
                    objectName:"taskBlankArea";parent:taskList;anchors.fill:parent;z:1;acceptedButtons:Qt.LeftButton
                    onPressed:function(mouse){if(mainWindow.pointInInlineDraft(Qt.point(mouse.x,mouse.y)) || taskList.itemAt(mouse.x+taskList.contentX,mouse.y+taskList.contentY))mouse.accepted=false}
                    onClicked: function(mouse){
                        if(quickEditor.pickerVisible || leaveDialog.visible || mainWindow.draggedTaskRow)return
                        if(mainWindow.pointInInlineDraft(Qt.point(mouse.x,mouse.y)))return
                        if(!taskList.itemAt(mouse.x+taskList.contentX,mouse.y+taskList.contentY))
                            mainWindow.navigateSafely(function(){quickEditor.close();mainWindow.clearTaskSelection();taskList.currentIndex=-1;taskList.forceActiveFocus()})
                    }
                    onDoubleClicked:function(mouse){
                        if(quickEditor.pickerVisible || leaveDialog.visible || mainWindow.draggedTaskRow || mainWindow.transientMenuOpen || mainWindow.pointInInlineDraft(Qt.point(mouse.x,mouse.y)))return
                        if(!taskList.itemAt(mouse.x+taskList.contentX,mouse.y+taskList.contentY))mainWindow.beginInlineTask()
                    }
                }
                keyNavigationWraps: false
                property bool keyboardNavigation: false
                onActiveFocusChanged: if(!activeFocus)keyboardNavigation=false
                section.property: "viewSection"
                section.delegate: Label { id:sectionLabel;required property string section; text: section; color: Theme.secondary; font.pixelSize: Theme.captionSize; height: section.length>0 ? Math.ceil(sectionMetrics.height)+12 : 0;visible: section.length>0;verticalAlignment: Text.AlignVCenter;FontMetrics {id:sectionMetrics;font:sectionLabel.font} }
                Keys.onReturnPressed: {const item=taskList.currentItem as TaskRow;if(item){if(mainWindow.batchMode)item.selectionRequested();else item.editRequested()}}
                Keys.onPressed: function(event){
                    if(event.modifiers===Qt.NoModifier &&
                       [Qt.Key_Up,Qt.Key_Down,Qt.Key_Home,Qt.Key_End,Qt.Key_PageUp,Qt.Key_PageDown].includes(event.key))
                        taskList.keyboardNavigation=true
                    if((event.modifiers & Qt.ControlModifier) && event.key===Qt.Key_A){mainWindow.selectAllTasks();event.accepted=true}
                    else if((event.modifiers & Qt.ShiftModifier) && (event.key===Qt.Key_Up || event.key===Qt.Key_Down)){
                        const index=Math.max(0,Math.min(taskList.count-1,taskList.currentIndex+(event.key===Qt.Key_Up ? -1 : 1)))
                        mainWindow.selectTasks(mainWindow.taskWorkspace.tasks.taskIdAt(index),event.modifiers);event.accepted=true
                    }else if((event.modifiers & Qt.ControlModifier) && (event.key===Qt.Key_Up || event.key===Qt.Key_Down)){const row=taskList.currentItem as TaskRow;if(row)row.moveRequested(event.key===Qt.Key_Up ? -1 : 1);event.accepted=true}
                    else if(event.key===Qt.Key_Menu || (event.key===Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))){const row=taskList.currentItem as TaskRow;if(row)mainWindow.showTaskContext(row.taskId,row.width/2,row.height/2);event.accepted=true}
                }
                Keys.onEscapePressed: function(event){if(mainWindow.batchMode)mainWindow.clearTaskSelection();else event.accepted=false}
                Keys.onSpacePressed: {const item=taskList.currentItem as TaskRow;if(item){if(mainWindow.batchMode)item.selectionRequested();else item.completeRequested()}}
                model: mainWindow.taskWorkspace.tasks
                ScrollBar.vertical: ScrollBar {objectName:"taskScrollBar";z:2}
                delegate: TaskRow {
                    id: taskRow
                    sharedContextMenu:taskContextMenu
                    workspace:mainWindow.taskWorkspace
                    required property int index
                    width: taskList.width-Theme.scrollGutter
                    readonly property bool nextRowDecorated: {
                        const next=index+1
                        if(next>=taskList.count)return false
                        const nextId=mainWindow.taskWorkspace.tasks.taskIdAt(next)
                        if(quickEditor.editing && mainWindow.editId===nextId)return true
                        if(mainWindow.batchMode)return taskSelection.contains(nextId)
                        return next===taskList.currentIndex &&
                               (taskList.keyboardNavigation || taskSelection.contains(nextId))
                    }
                    showSeparator: index<taskList.count-1 && ListView.section===ListView.nextSection && !nextRowDecorated
                    showCategory: !mainWindow.taskWorkspace.scope.startsWith("project:")
                    smartView: mainWindow.taskWorkspace.smartView
                    deleted: mainWindow.taskWorkspace.view==="trash"
                    completionText: mainWindow.taskWorkspace.view==="completed" ? qsTr("完成于 %1").arg(mainWindow.taskWorkspace.localReminder(mainWindow.taskWorkspace.task(taskId).completedAtUtc || "")) : mainWindow.taskWorkspace.view==="cancelled" ? qsTr("取消于 %1").arg(mainWindow.taskWorkspace.localReminder(mainWindow.taskWorkspace.task(taskId).cancelledAtUtc || "")) : ""
                    onSubtaskRequested: {const id=taskId;mainWindow.navigateSafely(function(){mainWindow.prepareInspectorPosition(id,null);mainWindow.loadEditor(id);mainWindow.selectEditorTab(1)})}
                    onRestoreRequested: mainWindow.taskWorkspace.changeState(taskId,rowVersion,"restore")
                    enabled: mainWindow.taskWorkspace.ready && !mainWindow.taskWorkspace.busy
                    onHeightChanged: if(expanded)quickFocusDelay.restart()
                    childrenExpanded: mainWindow.collapsedTaskIds.indexOf(taskId)<0 || search.text.length>0
                    onChildrenExpansionRequested: function(value){const id=taskId;mainWindow.navigateSafely(function(){quickEditor.close();mainWindow.collapsedTaskIds=value ? mainWindow.collapsedTaskIds.filter(item=>item!==id) : mainWindow.collapsedTaskIds.concat([id]);mainWindow.taskWorkspace.setTaskChildrenExpanded(id,value)})}
                    expanded: quickEditor.editing && mainWindow.editId===taskId
                    inlineEditor: expanded ? quickEditor : null
                    reduceMotion: (mainWindow.taskWorkspace.preferences.followSystemAccessibility ? mainWindow.taskWorkspace.systemAccessibility.reduceMotion : mainWindow.taskWorkspace.preferences.reduceMotion)
                    onEditorDetached: {if(!mainWindow.shuttingDown && mainWindow.inlineRow===taskRow){const reopen=quickEditor.editing;quickEditor.close();mainWindow.inlineRow=null;if(reopen){mainWindow.inlineAttachWanted=true;mainWindow.inlineAttachAttempts=0;Qt.callLater(mainWindow.attachQuickRow)}}}
                    highlighted: taskList.currentIndex === index
                    activeListSelection: mainWindow.active && taskList.activeFocus && !editor.visible
                    keyboardTarget: highlighted && activeListSelection && taskList.keyboardNavigation
                    detailsOpen: editor.visible && editorSession.sourceFromList && editorSession.sourceId===taskId
                    showTodayMarker: mainWindow.taskWorkspace.view!=="today"
                    selectionMode: mainWindow.batchMode
                    canReorder: mainWindow.taskWorkspace.taskReorderingAllowed && !isDone
                    dragThreshold: mainWindow.taskWorkspace.dragDistance
                    canDrag: mainWindow.taskWorkspace.ready && !mainWindow.taskWorkspace.busy && !isDone && !deleted
                    dragLayer: mainWindow.contentItem
                    onPointerStateChanged: function(held){if(held)mainWindow.taskPointerRow=taskRow;else if(mainWindow.taskPointerRow===taskRow)mainWindow.taskPointerRow=null}
                    onDragStateChanged: function(active){mainWindow.draggedTaskRow=active ? taskRow : null;if(active)taskList.currentIndex=index}
                    canMoveUp: index>0
                    canMoveDown: index<taskList.count-1
                    onMenuRequested: {
                        canMoveUp=mainWindow.taskWorkspace.canMoveTask(taskId,-1);canMoveDown=mainWindow.taskWorkspace.canMoveTask(taskId,1)
                        const task=mainWindow.taskWorkspace.task(taskId)
                        hasReminder=!!task.remindAtUtc || (!!task.schedule && task.schedule.alertMinutes>=0)
                        canActivate=task.taskStatus==="OPEN" && (task.planningState==="INBOX" || task.planningState==="SOMEDAY")
                    }
                    onImportantRequested: function(value){const id=taskId;mainWindow.navigateSafely(function(){const item=mainWindow.taskWorkspace.task(id);mainWindow.taskWorkspace.saveDetails(id,item.rowVersion,{important:value})})}
                    onCancelReminderRequested: {const id=taskId;mainWindow.navigateSafely(function(){const item=mainWindow.taskWorkspace.task(id);mainWindow.taskWorkspace.saveDetails(id,item.rowVersion,{remindAtUtc:"",reminderRepeat:"NONE"})})}
                    onDeleteRequested: mainWindow.requestDeleteTask(taskId)
                    onPinRequested: function(value){const id=taskId;mainWindow.navigateSafely(function(){const item=mainWindow.taskWorkspace.task(id);mainWindow.taskWorkspace.saveDetails(id,item.rowVersion,{pinned:value})})}
                    onMoveToViewRequested: function(view){mainWindow.moveTaskToNavigation(taskId,rowVersion,view)}
                    onEveningRequested: function(value){mainWindow.setTaskEvening(taskId,value)}
                    selectedForBatch: taskSelection.contains(taskId)
                    onSelectionRequested: mainWindow.toggleBatch(taskId,rowVersion)
                    onSelectionGestureRequested: function(modifiers){mainWindow.selectTasks(taskId,modifiers)}
                    onContextRequested: function(x,y){mainWindow.showTaskContext(taskId,x,y)}
                    onEditRequested: {if(!deleted){mainWindow.batchMode=false;taskSelection.single(taskId);taskList.currentIndex=index;mainWindow.openEditor(taskId)}else restoreRequested()}
                    onQuickEditRequested: {taskList.keyboardNavigation=false;taskSelection.single(taskId);taskList.currentIndex=index;if(!deleted)mainWindow.openQuickEditor(taskId);else taskList.forceActiveFocus()}
                    onCompleteRequested: {if(deleted)mainWindow.taskWorkspace.changeState(taskId,rowVersion,"restore");else mainWindow.completeRow(taskRow)}
                    onActivateRequested: {const id=taskId;mainWindow.navigateSafely(function(){const item=mainWindow.taskWorkspace.task(id);editor.close();mainWindow.taskWorkspace.saveTaskWithDetails(id,item.rowVersion,item.title,item.notes,"ACTIVE","","",false,{schedule:null})})}
                    onMoveRequested: function(direction) {const id=taskId;mainWindow.navigateSafely(function(){mainWindow.taskWorkspace.moveTask(id,direction)})}
                    onDropRequested: function(source) {const target=taskId;mainWindow.navigateSafely(function(){mainWindow.taskWorkspace.dropTask(source,target)})}
                }
                EmptyState {
                    anchors.centerIn: parent
                    width: Math.min(parent.width,420*Theme.scale)
                    visible: mainWindow.taskWorkspace.tasks.count === 0 && !mainWindow.newInlineDraft
                    heading: !mainWindow.taskWorkspace.ready ? qsTr("正在准备任务") : search.text.length>0 ? qsTr("没有匹配的任务") : mainWindow.taskWorkspace.view==="trash" ? qsTr("没有最近删除的任务") : mainWindow.taskWorkspace.view==="cancelled" ? qsTr("没有已取消的任务") : mainWindow.taskWorkspace.view==="completed" ? qsTr("还没有已完成的任务") : mainWindow.taskWorkspace.view==="today" ? qsTr("今天暂无待办") : mainWindow.taskWorkspace.view==="inbox" ? qsTr("收集箱为空") : qsTr("这里暂时没有任务")
                    detail: !mainWindow.taskWorkspace.ready ? "" : search.text.length>0 ? qsTr("换一个关键词，或清除筛选再试。") : mainWindow.taskWorkspace.view==="trash" ? qsTr("删除的任务可在这里恢复。") : mainWindow.taskWorkspace.view==="completed" ? qsTr("完成的任务按完成时间保留在这里。") : mainWindow.taskWorkspace.view==="cancelled" ? qsTr("已取消任务保留在这里，可重新打开。") : mainWindow.taskWorkspace.view==="logbook" ? qsTr("已结束的任务会保留在这里，方便回顾。") : qsTr("在上方记下任务，再安排时间和归属。")
                    actionText: !mainWindow.taskWorkspace.ready ? "" : search.text.length>0 ? qsTr("清除搜索") : mainWindow.taskWorkspace.view==="completed" || mainWindow.taskWorkspace.view==="trash" || mainWindow.taskWorkspace.view==="cancelled" || mainWindow.taskWorkspace.view==="logbook" ? "" : mainWindow.selectedTag || mainWindow.selectedProject ? qsTr("清除筛选") : qsTr("新建任务")
                    onTriggered: {if(search.text.length>0)search.clear();else if(mainWindow.selectedTag || mainWindow.selectedProject){mainWindow.selectedTag="";mainWindow.selectedProject="";mainWindow.taskWorkspace.setTagFilter("");mainWindow.taskWorkspace.setProjectFilter("")}else mainWindow.newTask("")}
                }
            }
            RowLayout {
                visible: mainWindow.taskContentVisible && mainWindow.taskWorkspace.view === "upcoming" && mainWindow.taskWorkspace.deadlineTasks.count>0
                Layout.fillWidth: true
                Label { text: qsTr("临近截止"); color: Theme.danger }
                ComboBox { id: approaching; Layout.fillWidth: true; model: mainWindow.taskWorkspace.deadlineTasks; textRole: "title"; valueRole: "taskId" }
                ActionButton {symbol: "expand"; text: qsTr("查看任务"); onClicked: mainWindow.openEditor(approaching.currentValue) }
            }
            RowLayout {
                id: pageFooter
                objectName: "pageFooter"
                visible: !mainWindow.toolPageVisible
                Layout.fillWidth: true
                Label {
                    visible: !pageHeading.showsCount
                    text: mainWindow.calendarVisible ? qsTr("任务") : qsTr("%1 项").arg(mainWindow.taskWorkspace.tasks.count)
                    color: Theme.secondary
                    elide: Text.ElideRight
                }
                Label {id: footerMetadata;objectName: "footerMetadata";visible: !pageHeading.inlineMetadata && text.length>0;text: mainWindow.headerMetadataText;color: Theme.secondary;font.pixelSize: Theme.captionSize;Layout.fillWidth: true;Layout.minimumWidth: 0;elide: Text.ElideRight}
                Item {visible: !footerMetadata.visible;Layout.fillWidth: true}
                ActionButton {symbol: "plus";visible: mainWindow.taskWorkspace.view === "upcoming";text: qsTr("未来%1天 · 再显示30天").arg(mainWindow.taskWorkspace.upcomingDays);onClicked: mainWindow.taskWorkspace.loadMoreUpcoming()}
                ActionButton {objectName:"undoTaskDeletion";symbol: "undo"; visible: mainWindow.taskWorkspace.canUndo; text: qsTr("撤销删除"); enabled: !mainWindow.taskWorkspace.busy; onClicked: mainWindow.taskWorkspace.undoDelete() }
                ActionButton {symbol: "undo";visible: mainWindow.taskWorkspace.canUndoEvent;text: qsTr("撤销删除事件");enabled: !mainWindow.taskWorkspace.busy;onClicked: mainWindow.taskWorkspace.undoEventDelete()}
                Label {
                    visible: !mainWindow.editingActive && (!mainWindow.taskWorkspace.ready || (mainWindow.taskWorkspace.busy && !mainWindow.taskWorkspace.backgroundBusy))
                    text: mainWindow.editingActive && mainWindow.draftDirty ? qsTr("详情有未保存修改") : !mainWindow.taskWorkspace.ready ? qsTr("数据未就绪") : qsTr("正在处理…")
                    color: Theme.secondary
                }
            }
        }
    }

    TapHandler {
        property string pressedTaskId:""
        enabled: editor.visible && !mainWindow.toolModalOpen
        onPressedChanged:if(pressed)pressedTaskId=mainWindow.editId
        acceptedButtons: Qt.LeftButton
        onTapped: function(point){if(pressedTaskId!==mainWindow.editId)return;const at=editor.mapFromItem(mainWindow.contentItem,point.position.x,point.position.y);if(at.x>=0 && at.x<=editor.width && at.y>=0 && at.y<=editor.height)return;Qt.callLater(function(){if(editor.visible && !mainWindow.pendingAction && !mainWindow.editorSaving && !mainWindow.toolModalOpen)mainWindow.navigateSafely(function(){editor.close()})})}
    }
    TapHandler {
        property int generation:-1
        enabled:mainWindow.newInlineDraft && quickEditor.editing && !quickEditor.pickerVisible && !mainWindow.transientMenuOpen && !catalogCreate.visible && !leaveDialog.visible && !windowSettings.visible
        acceptedButtons:Qt.LeftButton
        onPressedChanged:if(pressed)generation=mainWindow.inlineDraftGeneration
        onTapped:function(point){
            if(generation!==mainWindow.inlineDraftGeneration)return
            const at=quickEditor.mapFromItem(mainWindow.contentItem,point.position.x,point.position.y)
            if(at.x>=0 && at.x<=quickEditor.width && at.y>=0 && at.y<=quickEditor.height)return
            Qt.callLater(function(){if(mainWindow.newInlineDraft && !mainWindow.pendingAction && !mainWindow.editorSaving && !quickEditor.pickerVisible && !mainWindow.transientMenuOpen)mainWindow.navigateSafely(function(){editor.close();taskList.forceActiveFocus()})})
        }
    }
    Pane {
        id: editor
        objectName: "taskEditor"
        visible: false
        z: 20
        readonly property real bodyWidth: Math.min(width-24,mainWindow.inspectorExpanded ? 640*Theme.scale : width-24)
        readonly property real bodyInset: (width-bodyWidth)/2
        readonly property bool fitsRight: editorSession.sourcePoint.x+12+width<=mainWindow.width-12
        readonly property bool fitsLeft: editorSession.sourcePoint.x-12-width>=mainWindow.sidebarWidth+12
        readonly property real sourceX: !editorSession.sourceLocated ? (mainWindow.width+mainWindow.sidebarWidth-width)/2 : fitsRight ? editorSession.sourcePoint.x+12 : fitsLeft ? editorSession.sourcePoint.x-12-width : mainWindow.width-width-12
        readonly property real sourceY: !editorSession.sourceLocated ? (mainWindow.contentItem.height-height)/2 : fitsRight || fitsLeft ? editorSession.sourcePoint.y-32 : editorSession.sourcePoint.y+12
        x: mainWindow.inspectorExpanded ? mainWindow.sidebarWidth+12 : Math.max(mainWindow.sidebarWidth+12,Math.min(mainWindow.width-width-12,editorSession.positionedManually ? editorSession.anchor.x : sourceX))
        y: mainWindow.inspectorExpanded ? 12 : Math.max(12,Math.min(mainWindow.contentItem.height-height-12,editorSession.positionedManually ? editorSession.anchor.y : sourceY))
        width: mainWindow.inspectorExpanded ? mainWindow.width-mainWindow.sidebarWidth-24 : Math.min(420*Theme.scale,mainWindow.width-mainWindow.sidebarWidth-24)
        height: mainWindow.inspectorExpanded ? mainWindow.contentItem.height-24 : Math.min(mainWindow.contentItem.height-24,Math.max(240,inspectorPicker.active ? inspectorPicker.implicitHeight+editorHeader.implicitHeight+32 : mainWindow.editorTab===1 ? subtasks.contentHeight+160 : editorFields.implicitHeight+editorHeader.implicitHeight+(editorTabs.visible ? editorTabs.implicitHeight+8 : 0)+32+(parentTaskBack.visible ? parentTaskBack.implicitHeight+4 : 0)+(editorError.visible ? editorError.implicitHeight+8 : 0)))
        padding: 0
        function open() {visible=true}
        function verifyLeafDetails() {
            if(!visible || mainWindow.editorTab!==0 || !mainWindow.editorIsSubtask || !editorScroll.visible || subtasks.visible || newSubtask.visible)return "child surface state"
            const titleHost=mainWindow.inspectorExpanded ? editorScroll : editor
            const at=editTitle.mapToItem(titleHost,0,0)
            if(at.y<0 || at.y+editTitle.height>titleHost.height+1 || editorScroll.height<96)return "child detail title outside viewport"
            return "PASS"
        }
        function close() {temporal.finish(false);taskHistoryDialog.close();inspectorPicker.close();mainWindow.inlineAttachWanted=false;timingFields.closePickers();startDate.closePicker();deadline.closePicker();reminder.closePicker();quickEditor.close();visible=false;if(mainWindow.editorSaveError && mainWindow.taskWorkspace.validationError)mainWindow.taskWorkspace.clearError();mainWindow.editorSaveError=false}
        onWidthChanged: if(visible)Qt.callLater(function(){mainWindow.ensureEditorFocus(mainWindow.activeFocusItem)})
        onHeightChanged: if(visible)Qt.callLater(function(){mainWindow.ensureEditorFocus(mainWindow.activeFocusItem)})
        background: PopoverSurface {objectName:"taskEditorSurface";attached:!mainWindow.inspectorExpanded && editorSession.hasSource && !editorSession.positionedManually;sourcePoint:Qt.point(editorSession.sourcePoint.x-editor.x,editorSession.sourcePoint.y-editor.y)}
        contentItem: ColumnLayout {
        objectName:"popoverFieldGroup"
        spacing: 0
        RowLayout {
            id: editorHeader
            Layout.fillWidth: true
            Layout.topMargin: 8
            Layout.bottomMargin: 4
            Layout.leftMargin: editor.bodyInset
            Layout.rightMargin: editor.bodyInset
            RowLayout {id:headerBackHost;visible:mainWindow.inspectorExpanded}
            RowLayout {id: headerTitleHost;visible: !mainWindow.inspectorExpanded;Layout.fillWidth: true}
            Label {visible: mainWindow.inspectorExpanded;text: mainWindow.editorIsSubtask ? qsTr("子任务") : qsTr("任务");font.pixelSize: Theme.bodySize;font.weight: Font.DemiBold;Layout.fillWidth: true}
            IconToolButton {parent:mainWindow.inspectorExpanded ? headerBackHost : headerDismissHost;objectName: "returnFromEditor";contentItem: AppIcon {name: mainWindow.editorReturnTaskId ? "left" : "close"} Accessible.name: mainWindow.editorReturnTaskId ? qsTr("返回父任务的子任务列表，Esc") : mainWindow.calendarVisible ? qsTr("返回日历，Esc") : qsTr("返回任务列表，Esc");enabled: !mainWindow.taskWorkspace.busy;onClicked: mainWindow.returnFromDetails()}
            IconToolButton {
                id: inspectorGrip;objectName:"taskEditorDragHandle";visible:!mainWindow.inspectorExpanded
                Layout.preferredWidth:32;Layout.preferredHeight:32
                Accessible.name:qsTr("移动任务面板，方向键移动，Esc取消拖动")
                hintText:qsTr("拖动移动任务面板");hintBlocked:inspectorDrag.pressed
                contentItem:AppIcon {name:"grip";ink:Theme.secondary}
                function movePanel(dx,dy){editorSession.anchor=Qt.point(Math.max(mainWindow.sidebarWidth+12,Math.min(mainWindow.width-editor.width-12,editor.x+dx)),Math.max(12,Math.min(mainWindow.contentItem.height-editor.height-12,editor.y+dy)));editorSession.positionedManually=true}
                Keys.onPressed:function(event){if([Qt.Key_Left,Qt.Key_Right,Qt.Key_Up,Qt.Key_Down].indexOf(event.key)<0)return;const step=event.modifiers & Qt.ShiftModifier ? 32 : 8;movePanel(event.key===Qt.Key_Left ? -step : event.key===Qt.Key_Right ? step : 0,event.key===Qt.Key_Up ? -step : event.key===Qt.Key_Down ? step : 0);event.accepted=true}
                MouseArea {
                    id:inspectorDrag;objectName:"taskEditorDragArea";anchors.fill:parent;cursorShape:pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor;preventStealing:true
                    property point pressPoint;property point startPosition;property point oldAnchor;property bool oldManual:false;property bool moved:false;property bool cancelled:false
                    function cancel(){if(!pressed)return;cancelled=true;editorSession.anchor=oldAnchor;editorSession.positionedManually=oldManual}
                    onPressed:function(mouse){inspectorGrip.forceActiveFocus();pressPoint=mapToItem(mainWindow.contentItem,mouse.x,mouse.y);startPosition=Qt.point(editor.x,editor.y);oldAnchor=editorSession.anchor;oldManual=editorSession.positionedManually;moved=false;cancelled=false}
                    onPositionChanged:function(mouse){if(!pressed || cancelled)return;const at=mapToItem(mainWindow.contentItem,mouse.x,mouse.y);const dx=at.x-pressPoint.x,dy=at.y-pressPoint.y;if(!moved && Math.abs(dx)+Math.abs(dy)<mainWindow.taskWorkspace.dragDistance)return;moved=true;inspectorGrip.movePanel(startPosition.x+dx-editor.x,startPosition.y+dy-editor.y)}
                    onCanceled:cancel()
                }
                Shortcut {sequence:"Escape";enabled:inspectorDrag.pressed;onActivated:inspectorDrag.cancel()}
            }
            WidgetAction {visible:!mainWindow.newInlineDraft && !mainWindow.editorIsSubtask && !mainWindow.editorHasChildren && mainWindow.editorTab===0;symbol:"subtasks";description:qsTr("添加子任务");onClicked:mainWindow.selectEditorTab(1)}
            WidgetAction {objectName:"toggleTaskEditorSize";focusPolicy:Qt.TabFocus;symbol: mainWindow.inspectorExpanded ? "collapse" : "expand";description: mainWindow.inspectorExpanded ? qsTr("收起任务面板") : qsTr("展开任务面板");onClicked: mainWindow.toggleInspectorSize()}
            Label {visible: mainWindow.inspectorExpanded && (mainWindow.draftDirty || (mainWindow.taskWorkspace.busy && !mainWindow.taskWorkspace.backgroundBusy));text: mainWindow.taskWorkspace.busy && !mainWindow.taskWorkspace.backgroundBusy ? qsTr("正在处理…") : qsTr("未保存");font.pixelSize: Theme.captionSize;color: Theme.secondary}
            Button {objectName: "saveTaskEditor";text: qsTr("保存");visible: mainWindow.draftDirty && mainWindow.inspectorExpanded;highlighted: true;enabled: !mainWindow.taskWorkspace.busy;onClicked: {mainWindow.pendingAction=null;mainWindow.saveEditor()}}
            IconToolButton {
                objectName: "editorMore";visible:!mainWindow.newInlineDraft;contentItem: AppIcon {name: "more"} Accessible.name: qsTr("任务操作");enabled: !mainWindow.taskWorkspace.busy
                onClicked: editorMenu.open()
                DS.Menu {
                    id: editorMenu
                    MenuItem {objectName: "taskInfoToggle";text: qsTr("查看编辑记录");onTriggered: {mainWindow.taskWorkspace.requestTaskEditHistory(mainWindow.editId);taskHistoryDialog.open()}}
                    MenuItem {text:qsTr("查看周期记录");visible:!!timingFields.cycleSnapshot.rowVersion;onTriggered:{mainWindow.taskWorkspace.requestTaskEditHistory(mainWindow.editId);taskHistoryDialog.open()}}
                    MenuItem {text:qsTr("跳过本轮");visible:!!timingFields.cycleSnapshot.active && mainWindow.editStatus==="OPEN";onTriggered:mainWindow.navigateSafely(function(){const item=mainWindow.taskWorkspace.task(mainWindow.editId);const cycle=item.cycle;if(cycle && mainWindow.taskWorkspace.changeCycleOccurrence(item.taskId,item.rowVersion,cycle.rowVersion,cycle.occurrenceKey,"skipOccurrence"))editor.close()})}
                    DS.MenuSeparator {}
                    MenuItem {text: qsTr("放弃本次修改…");visible: mainWindow.draftDirty;onTriggered: mainWindow.requestDiscardEditor()}
                    DS.MenuSeparator {}
                    MenuItem {text: qsTr("取消任务");enabled: mainWindow.editStatus==="OPEN";onTriggered: mainWindow.navigateSafely(function(){mainWindow.taskWorkspace.changeState(mainWindow.editId,mainWindow.editVersion,"cancel");editor.close()})}
                    DS.MenuItem {text: qsTr("删除任务");destructive: true;onTriggered: mainWindow.requestDeleteTask(mainWindow.editId)}
                }
            }
            RowLayout {id:headerDismissHost;visible:!mainWindow.inspectorExpanded}
        }
        Label {id: editorError;objectName: "editorSaveError";Layout.fillWidth: true;Layout.leftMargin: editor.bodyInset;Layout.rightMargin: editor.bodyInset;Layout.bottomMargin: 8;wrapMode: Text.Wrap;visible: text.length>0;text: mainWindow.editConflict || mainWindow.taskWorkspace.errorText;color: Theme.danger;font.pixelSize: Theme.captionSize}
        Button {visible:mainWindow.editCanReload;enabled:!mainWindow.taskWorkspace.busy;Layout.leftMargin:editor.bodyInset;text:qsTr("比较并合并…");onClicked:mainWindow.reloadEditorSnapshot()}
        InspectorTabs {
            id: editorTabs
            objectName: "taskEditorTabs";visible: !mainWindow.newInlineDraft && !inspectorPicker.active && (mainWindow.inspectorExpanded || mainWindow.editorHasChildren || mainWindow.editorTab===1) && (!mainWindow.editorIsSubtask || mainWindow.editorHasChildren)
            Layout.preferredWidth:Math.min(implicitWidth,editor.bodyWidth);Layout.alignment:Qt.AlignHCenter
            Layout.topMargin:2;Layout.bottomMargin:6
            model: [qsTr("详情"),mainWindow.editorIsSubtask ? qsTr("已有下级") : qsTr("子任务")];currentIndex: mainWindow.editorTab;onActivated: function(index){mainWindow.selectEditorTab(index)}
        }
        ActionButton {
            id:parentTaskBack
            objectName: "returnToParentSubtasks";visible: mainWindow.editorReturnTaskId.length>0 && mainWindow.editorTab===0
            Layout.leftMargin: editor.bodyInset;Layout.rightMargin: editor.bodyInset;Layout.bottomMargin: 4
            symbol: "left";text: qsTr("%1 · 子任务").arg(mainWindow.taskWorkspace.task(mainWindow.editorReturnTaskId).title || qsTr("父任务"));font.pixelSize: Theme.captionSize
            onClicked: mainWindow.returnToParentTasks()
        }
        TaskInspectorPicker {id:inspectorPicker;objectName:"taskInspectorPicker";workspace:mainWindow.taskWorkspace;visible:active;Layout.fillWidth:true;Layout.fillHeight:true;Layout.margins:12}
        GridLayout {
            visible: !inspectorPicker.active
            Layout.fillWidth: true;Layout.fillHeight: true;columns: 1
            ColumnLayout {
                visible: mainWindow.editorTab===1;Layout.fillWidth: true;Layout.fillHeight: true
                Layout.leftMargin: editor.bodyInset;Layout.rightMargin: editor.bodyInset;Layout.topMargin: 8;Layout.bottomMargin: 8;spacing: 4
                Label {text: mainWindow.editorRootTitle;font.pixelSize: Theme.navigationSize;font.weight: Font.DemiBold;Layout.fillWidth: true;elide: Text.ElideRight}
                TextField {id: newSubtask;enabled: !mainWindow.taskWorkspace.busy || mainWindow.taskWorkspace.backgroundBusy;objectName: "newSubtaskTitle";visible: !mainWindow.editorIsSubtask;Layout.fillWidth: true;placeholderText: qsTr("添加子任务，Enter 确认");font.pixelSize: Theme.listTitleSize;onTextEdited: {const drafts=Object.assign({},mainWindow.pendingSubtaskTitles);drafts[mainWindow.editorRootId]=text;mainWindow.pendingSubtaskTitles=drafts} onAccepted: {const textValue=text;mainWindow.navigateSafely(function(){mainWindow.taskWorkspace.createSubtask(textValue,mainWindow.editorRootId)})}}
                ListView {
                    id: subtasks;objectName: "subtaskList";Layout.fillWidth: true;Layout.fillHeight: true;Layout.minimumHeight: 96;clip: true;model: []
                    cacheBuffer: 0
                    DS.ScrollPhysics {target: subtasks}
                    ScrollBar.vertical: ScrollBar {}
                    function refresh(){model=mainWindow.taskWorkspace.subtaskChoices(mainWindow.editorRootId)}
                    function centerForVerification(id){for(let i=0;i<count;i++){const row=itemAtIndex(i);if(!row || row.taskId!==id || !row.visible)continue;const at=row.mapToItem(subtasks,0,0);if(at.y<0 || at.y+row.height>height)return {};const scene=row.mapToItem(null,row.width*0.45,row.height/2);return {x:scene.x,y:scene.y}}return {}}
                    function openForVerification(id){for(let i=0;i<count;i++){const row=itemAtIndex(i);if(row && row.taskId===id && row.visible && row.width>0){row.clicked();return true}}return false}
                    delegate: ItemDelegate {
                        id: childRow
                        required property var modelData
                        readonly property string taskId: modelData.taskId
                        objectName: "subtaskEntry-"+taskId
                        enabled: !mainWindow.taskWorkspace.busy || mainWindow.taskWorkspace.backgroundBusy
                        width: subtasks.width-Theme.scrollGutter;implicitHeight: Math.max(40,contentItem.implicitHeight+4)
                        leftPadding: 0;rightPadding: 0;topPadding: 2;bottomPadding: 2
                        Accessible.name: qsTr("打开子任务详情：%1").arg(modelData.title)
                        onClicked: mainWindow.openSubtask(taskId)
                        contentItem: RowLayout {
                            spacing: 6
                            IconToolButton {
                                objectName: "completeSubtask-"+childRow.taskId
                                contentItem: AppIcon {name: childRow.modelData.taskStatus==="OPEN" ? "circle" : "check"}
                                Accessible.name: (childRow.modelData.taskStatus==="OPEN" ? qsTr("完成子任务：") : qsTr("重新打开子任务："))+childRow.modelData.title
                                onClicked: {const item=childRow.modelData;mainWindow.navigateSafely(function(){mainWindow.taskWorkspace.changeState(item.taskId,item.rowVersion,item.taskStatus==="OPEN" ? "complete" : "reopen")})}
                            }
                            ColumnLayout {
                                Layout.fillWidth: true;spacing: 2
                                Label {text: childRow.modelData.title;Layout.fillWidth: true;elide: Text.ElideRight;font.pixelSize: Theme.listTitleSize;font.strikeout: childRow.modelData.taskStatus!=="OPEN"}
                                Label {text: [childRow.modelData.notes || "",childRow.modelData.startOn || "",childRow.modelData.deadlineOn ? qsTr("结束 %1").arg(childRow.modelData.deadlineOn) : ""].filter(value=>value.length>0).join(" · ");visible: text.length>0;Layout.fillWidth: true;maximumLineCount: 1;elide: Text.ElideRight;font.pixelSize: Theme.captionSize;color: Theme.secondary}
                            }
                            WidgetAction {objectName: "subtaskDetails-"+childRow.taskId;symbol: "info";description: qsTr("子任务详情：%1").arg(childRow.modelData.title);hintText:qsTr("编辑子任务详情");onClicked: mainWindow.openSubtask(childRow.taskId)}
                        }
                    }
                    Label {anchors.centerIn: parent;visible: subtasks.count===0;text: qsTr("还没有子任务");font.pixelSize: Theme.captionSize;color: Theme.secondary}
                    Connections {target: mainWindow.taskWorkspace;function onStateChanged(){subtasks.refresh()}}
                    Connections {target: mainWindow;function onEditorRootIdChanged(){subtasks.refresh()}}
                }
            }
        Item {
            id:editorViewport;visible:mainWindow.editorTab===0;Layout.fillWidth:true;Layout.fillHeight:true
            Layout.leftMargin:editor.bodyInset;Layout.rightMargin:editor.bodyInset;Layout.bottomMargin:12
        Flickable {
            DS.ScrollPhysics {target: editorScroll}
            id: editorScroll
            visible: mainWindow.editorTab===0
            anchors.fill:parent;anchors.rightMargin:Theme.scrollGutter
            objectName: "taskEditorScroll"
            contentWidth: width
            contentHeight: editorFields.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            flickableDirection: Flickable.VerticalFlick
            clip: true
            // A deliberate scroll wins over a queued focus reveal.
            onMovementStarted: {mainWindow.editorManualScroll=true;editorFocusDelay.stop()}
            WheelHandler {
                target: null
                blocking: false
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                onWheel: function(event) {if(editorScroll.contentHeight<=editorScroll.height+1){event.accepted=true;return}mainWindow.editorManualScroll=true;editorFocusDelay.stop();event.accepted=false}
            }
            onContentHeightChanged: if(editor.visible)editorFocusDelay.restart()
            ScrollBar.vertical: ScrollBar {
                objectName: "editorScrollBar"
                parent:editorViewport
                x: editorViewport.width-width;y:editorScroll.y;height:editorScroll.height
                opacity:editorScroll.visible ? 1 : 0;enabled:editorScroll.visible
                policy: ScrollBar.AsNeeded
            }
            ColumnLayout {
            id: editorFields
            onHeightChanged: if(editor.visible)editorFocusDelay.restart()
            width: editorScroll.width
            x: (editorScroll.width-width)/2
            spacing: Theme.fieldGap
            enabled: !mainWindow.taskWorkspace.busy || mainWindow.taskWorkspace.backgroundBusy
            Control {
                Layout.fillWidth: true
                padding: 0
                topPadding: mainWindow.inspectorExpanded ? 8 : 0
                bottomPadding: mainWindow.inspectorExpanded ? 8 : 0
                implicitHeight: implicitContentHeight+topPadding+bottomPadding
                background: Rectangle {color: "transparent"}
                contentItem: ColumnLayout {
                    id: titleNotesStack
                    spacing: 4
                    RowLayout {id:expandedTitleHost;visible:mainWindow.inspectorExpanded;Layout.fillWidth:true}
            TextField {
                id: editTitle;objectName: "editTaskTitle";Layout.fillWidth: true
                parent: mainWindow.inspectorExpanded ? expandedTitleHost : headerTitleHost
                placeholderText: qsTr("任务标题");Accessible.name: qsTr("任务标题")
                font.pixelSize: Theme.taskTitleSize;font.weight: Font.DemiBold
                leftPadding: 0;rightPadding: 0
                background: Rectangle {color: "transparent";radius:Theme.controlRadius;border.width:editTitle.activeFocus && Theme.highContrast ? 1 : 0;border.color:Theme.accent}
                onTextChanged: mainWindow.markDirty()
            }
            TextArea {
                id: editNotes;objectName: "editTaskNotes";Layout.fillWidth: true
                implicitHeight: Math.max(24,contentHeight+topPadding+bottomPadding)
                leftPadding: 0;rightPadding: 0
                placeholderText: qsTr("添加备注…");Accessible.name: qsTr("备注");wrapMode: TextEdit.Wrap
                background: Rectangle {color: "transparent";Rectangle {anchors.bottom: parent.bottom;width: parent.width;height: 1;visible: editNotes.activeFocus;color: Theme.accent}}
                onTextChanged: {mainWindow.markDirty();if(activeFocus)mainWindow.editorManualScroll=false}
                // Native IME/cursor updates can arrive after a wheel event.
                // Only deliberate editing input overrides the manual scroll.
                Keys.onPressed: function(event){mainWindow.editorManualScroll=false;Qt.callLater(mainWindow.ensureNotesCursor);event.accepted=false}
                TapHandler {onPressedChanged: if(pressed){mainWindow.editorManualScroll=false;Qt.callLater(mainWindow.ensureNotesCursor)}}
                onCursorPositionChanged: Qt.callLater(mainWindow.ensureNotesCursor)
                onCursorRectangleChanged: Qt.callLater(mainWindow.ensureNotesCursor)
            }
                }
            }
            DetailSection {
                objectName:"editorDateTimeSection";plain:true;symbol:"calendar"
                ColumnLayout {id:arrangementHost;Layout.fillWidth:true}
                TaskTemporalFields {
                    id:temporal;workspace:mainWindow.taskWorkspace;taskId:mainWindow.editId
                    startName:"editStartDate";endName:"editDeadlineDate";reminderName:"editorReminder"
                    parent:quickArrangement.visible?quickArrangementBody:arrangementHost
                    persistOnApply:!mainWindow.newInlineDraft && !!mainWindow.editId
                    onSaveRequested:{
                        if(!mainWindow.draftDirty)return
                        const id=mainWindow.editId
                        mainWindow.pendingAction=editor.visible ? function(){mainWindow.loadEditor(id)} : null
                        if(!mainWindow.saveEditor())mainWindow.pendingAction=null
                    }
                    showEntry:!quickArrangement.visible
                    inlinePickers:editor.visible && !quickArrangement.visible
                    onPickerRequested:function(field,kind){inspectorPicker.openFor(field,kind)}
                    onDatesChanged:function(value){mainWindow.dateDraftChanged(value)}
                    onEdited:mainWindow.markDirty()
                    onOpenedChanged:if(opened){mainWindow.arrangementDirtyBefore=mainWindow.draftDirty;mainWindow.arrangementPlanningBefore=mainWindow.draftPlanningState;mainWindow.arrangementFocusBefore=mainWindow.draftTodayFocus;mainWindow.arrangementEveningBefore=mainWindow.draftEvening}
                    onApplied:if(quickArrangement.visible)quickArrangement.close()
                    onCancelled:{
                        mainWindow.draftDirty=mainWindow.arrangementDirtyBefore
                        mainWindow.draftDatesDirty=datesEdited
                        mainWindow.draftPlanningState=mainWindow.arrangementPlanningBefore
                        mainWindow.draftTodayFocus=mainWindow.arrangementFocusBefore
                        mainWindow.draftEvening=mainWindow.arrangementEveningBefore
                        if(quickArrangement.visible)quickArrangement.close()
                    }
                }
            }
            TaskDetailsFields {
                id: extraFields
                inspectorMode:editor.visible
                onYChanged: if(editor.visible)editorFocusDelay.restart()
                onHeightChanged: if(editor.visible)editorFocusDelay.restart()
                infoExpanded: taskHistoryDialog.visible
                objectName: "taskDetailsFields"
                creationMode:mainWindow.newInlineDraft
                Layout.fillWidth: true
                workspace: mainWindow.taskWorkspace
                onFocusRequested: function(item){mainWindow.editorFocusTarget=item;editorFocusDelay.restart()}
                onCreateCatalogRequested: function(kind){catalogCreate.showFor(kind)}
                onDraftChanged: mainWindow.markDirty()
                onOpenEvent: function(id){mainWindow.navigateSafely(function(){editor.close();calendarPanel.openEvent(id)})}
            }

            }
        }
        }
        }

        }
    }

    Pane {
        id: taskHistoryDialog;objectName:"taskEditHistoryDialog";parent:editor;anchors.fill:parent;visible:false;z:30;padding:12
        function open(){visible=true;forceActiveFocus()}
        function close(){visible=false}
        background:Rectangle{color:Theme.content;radius:Theme.panelRadius;border.color:Theme.separator}
        contentItem:ColumnLayout {
            RowLayout {Layout.fillWidth:true;WidgetAction{symbol:"left";description:qsTr("返回任务详情");onClicked:taskHistoryDialog.close()} Label{Layout.fillWidth:true;text:qsTr("任务记录");font.weight:Font.DemiBold}}
            ScrollView {id:historyScroll;Layout.fillWidth:true;Layout.fillHeight:true;clip:true
                ColumnLayout {width:historyScroll.availableWidth;spacing:12
                    Label{text:qsTr("创建于 %1").arg(mainWindow.taskWorkspace.localReminder(extraFields.taskData.createdAtUtc || ""));Layout.fillWidth:true;wrapMode:Text.Wrap;color:Theme.secondary}
                    Label{visible:mainWindow.taskWorkspace.historyLoading;text:qsTr("正在读取…")}
                    Label {visible:mainWindow.taskWorkspace.taskCycleHistory.length>0;text:qsTr("周期记录");font.weight:Font.DemiBold}
                    Repeater {model:mainWindow.taskWorkspace.taskCycleHistory
                        Label {required property var modelData;Layout.fillWidth:true;wrapMode:Text.Wrap
                            text:qsTr("%1 · %2").arg(mainWindow.taskWorkspace.localReminder(modelData.startAt)).arg(modelData.revokedAt?qsTr("已撤销"):modelData.outcome==="SKIPPED"?qsTr("已跳过"):qsTr("已完成"))}
                    }
                    Button {visible:mainWindow.taskWorkspace.taskCycleHistory.length>=50 && !mainWindow.taskWorkspace.historyLoading;text:qsTr("加载更多周期记录");onClicked:mainWindow.taskWorkspace.loadMoreCycleHistory()}
                    Label{visible:!mainWindow.taskWorkspace.historyLoading && mainWindow.taskWorkspace.taskEditHistory.length===0;text:qsTr("尚无编辑记录")}
                    Repeater{model:mainWindow.taskWorkspace.taskEditHistory
                        ColumnLayout{required property var modelData;Layout.fillWidth:true
                            Label{text:mainWindow.taskWorkspace.localReminder(modelData.editedAt);font.pixelSize:Theme.captionSize;color:Theme.secondary}
                            Label{text:modelData.summary;textFormat:Text.PlainText;Layout.fillWidth:true;wrapMode:Text.Wrap}
                        }
                    }
                }
            }
        }
        Shortcut{sequence:"Escape";enabled:taskHistoryDialog.visible;onActivated:taskHistoryDialog.close()}
    }

    TaskQuickEditor {
        id: quickEditor
        parent: mainWindow.newInlineDraft ? taskList.footerItem : mainWindow.inlineRow ? mainWindow.inlineRow.editorHost : mainWindow.contentItem
        x:mainWindow.newInlineDraft ? Theme.listInset+(mainWindow.taskWorkspace.smartView || !mainWindow.taskWorkspace.tasks.hasHierarchy ? 0 : Theme.hierarchyGutter+Math.max(0,Theme.iconSize+12-32)) : 0
        y:mainWindow.newInlineDraft ? 2 : 0
        width: parent ? parent.width-x-(mainWindow.newInlineDraft ? 10 : 0) : 0
        height: implicitHeight
        workspace: mainWindow.taskWorkspace
        creationMode:mainWindow.newInlineDraft
        titleTopInset:mainWindow.inlineRow ? (mainWindow.inlineRow as TaskRow).titleTopInset : quickEditor.defaultTitleTopInset
        guardActive: leaveDialog.visible || catalogCreate.visible || mainWindow.editorSaving
        timeRangeOpen: quickArrangement.visible || timingFields.rangePickerVisible
        timeSummary:temporal.summary
        important: extraFields.importantValue
        onImportantEdited:function(value){extraFields.setImportant(value)}
        onTimeRangeRequested:function(source){quickArrangement.openFor(source)}
        dirty: mainWindow.draftDirty
        conflictText:mainWindow.editConflict;canReload:mainWindow.editCanReload
        onReloadRequested:mainWindow.reloadEditorSnapshot()
        destinations: extraFields.destinations;tags: extraFields.tags;tagIds: extraFields.tagIds;destinationId: extraFields.selectedDestination.id
        onEditingChanged: if(!editing){mainWindow.inlineAttachWanted=false;mainWindow.inlineRow=null;mainWindow.quickFocusTarget=null;quickFocusDelay.stop()}
        onDestinationEdited: function(kind,id){extraFields.selectDestination(kind,id,"")}
        onTagEdited: function(id,checked){extraFields.toggleTag(id,checked)}
        onCreateCatalogRequested: function(kind){catalogCreate.showFor(kind)}
        onFocusRequested: function(item){mainWindow.quickManualScroll=false;mainWindow.quickFocusTarget=item;quickFocusDelay.restart()}
        onCompleteRequested: if(mainWindow.inlineRow)mainWindow.completeRow(mainWindow.inlineRow)
        titleText: editTitle.text;notesText: editNotes.text;startOn: startDate.text;deadlineOn: deadline.text
        onTitleEdited: function(value){editTitle.text=value}
        onNotesEdited: function(value){editNotes.text=value}
        onDetailsRequested: {if(mainWindow.newInlineDraft)mainWindow.prepareInspectorPosition("",null);close();editor.open();editTitle.forceActiveFocus()}
        onCloseRequested: {if(mainWindow.newInlineDraft){mainWindow.cancelInlineDraft();taskList.forceActiveFocus()}else if(!leaveDialog.visible)mainWindow.navigateSafely(function(){editor.close();taskList.forceActiveFocus()})}
        onSaveRequested: {mainWindow.pendingAction=null;mainWindow.saveEditor()}
    }

    Popup {
        id:quickArrangement;objectName:"quickArrangementPopup";parent:Overlay.overlay
        width:Math.min(420*Theme.scale,parent.width-24)
        height:Math.min(parent.height-24,quickArrangementBody.implicitHeight+2*padding)
        padding:10;margins:8;focus:true;modal:true;closePolicy:Popup.CloseOnEscape | Popup.CloseOnPressOutside
        Overlay.modal:Item {}
        background:PopoverSurface {}
        property Item anchorItem:null
        function openFor(source) {
            anchorItem=source
            open();temporal.startEditing();placeAtAnchor()
            Qt.callLater(function(){if(quickArrangement.visible)startDate.forceActiveFocus(Qt.PopupFocusReason)})
        }
        function placeAtAnchor() {
            if(!anchorItem)return
            const at=anchorItem.mapToItem(parent,0,anchorItem.height+4)
            x=Math.max(12,Math.min(at.x,parent.width-width-12))
            y=Math.max(12,Math.min(at.y,parent.height-height-12))
        }
        onHeightChanged:if(visible)placeAtAnchor()
        onClosed:{temporal.finish(false);if(anchorItem && anchorItem.visible)anchorItem.forceActiveFocus(Qt.PopupFocusReason)}
        contentItem:ScrollView {
            id:quickArrangementScroll;clip:true;contentWidth:availableWidth
            ColumnLayout {id:quickArrangementBody;width:quickArrangementScroll.availableWidth}
        }
    }

    Dialog {
        id: leaveDialog
        objectName: "unsavedChangesDialog"
        parent: mainWindow.contentItem
        anchors.centerIn: parent
        title: qsTr("有未保存的修改")
        modal: true
        closePolicy: Popup.NoAutoClose
        width: Math.min(560,parent.width-32)
        Label {width: leaveDialog.availableWidth;wrapMode: Text.Wrap;text: qsTr("保存修改后继续，或明确放弃此次编辑。")}
        Shortcut {sequence: "Escape";enabled: leaveDialog.visible;onActivated: {mainWindow.pendingAction=null;mainWindow.forceQuit=false;leaveDialog.close()}}
        footer: Flow {
            padding: 16;spacing: 8
            Button { objectName: "cancelLeave"; text: qsTr("继续编辑"); onClicked: { mainWindow.pendingAction = null; mainWindow.forceQuit=false;leaveDialog.close() } }
            Button {
                objectName: "discardDraft"
                text: qsTr("放弃修改")
                palette.buttonText: Theme.danger
                onClicked: {
                    mainWindow.draftDirty = false
                    const action = mainWindow.pendingAction
                    mainWindow.pendingAction = null
                    leaveDialog.close()
                    if (action) action()
                }
            }
            Button { objectName: "saveDraftThenContinue";text: qsTr("保存后继续"); onClicked: { leaveDialog.close(); mainWindow.saveEditor() } }
        }
    }

    Dialog {
        id: deleteParentConfirm;objectName: "deleteParentConfirm";parent: mainWindow.contentItem;anchors.centerIn: parent
        title: qsTr("删除父任务？");modal: true;width: Math.min(420*Theme.scale,parent.width-32)
        contentItem: Label {text: qsTr("“%1”及其全部子任务将移到最近删除。你可以一并恢复它们；此前单独删除的子任务不会被恢复。").arg(mainWindow.deleteTaskTarget.title || "");wrapMode: Text.Wrap}
        footer: ActionBar {
            Button {objectName: "cancelDeleteParent";text: qsTr("取消");onClicked: deleteParentConfirm.close()}
            Button {objectName: "confirmDeleteParent";text: qsTr("删除任务及子任务");palette.buttonText: Theme.danger;enabled: !mainWindow.taskWorkspace.busy;onClicked: {const item=mainWindow.deleteTaskTarget;deleteParentConfirm.close();editor.close();mainWindow.taskWorkspace.changeState(item.taskId,item.rowVersion,"delete")}}
        }
    }
    DS.Menu {
        id: categoryContextMenu;objectName: "categoryContextMenu";parent: Overlay.overlay
        MenuItem {objectName: "renameCatalog";text: qsTr("重命名…");onTriggered: {mainWindow.manageCatalogItem(mainWindow.catalogContextItem,false);catalogEdit.renameOnly=true}}
        MenuItem {text: qsTr("编辑%1…").arg(mainWindow.catalogContextItem.kind==="tag" ? qsTr("标签") : qsTr("分类"));onTriggered: mainWindow.manageCatalogItem(mainWindow.catalogContextItem,false)}
        DS.MenuSeparator {}
        MenuItem {text: qsTr("新建二级分类…");visible: mainWindow.catalogContextItem.kind!=="tag" && !mainWindow.catalogContextItem.parentId;onTriggered: mainWindow.createChildCategory(mainWindow.catalogContextItem.id)}
        MenuItem {text: mainWindow.catalogContextItem.parentId ? qsTr("移动 / 提升为一级…") : qsTr("移为二级分类…");visible: mainWindow.catalogContextItem.kind==="project";onTriggered: mainWindow.manageCatalogItem(mainWindow.catalogContextItem,true)}
        DS.MenuSeparator {}
        MenuItem {text: qsTr("上移");visible: mainWindow.taskWorkspace.canMoveCatalog(mainWindow.catalogContextItem.kind || "",mainWindow.catalogContextItem.id || "",-1);onTriggered: mainWindow.catalogAction("up")}
        MenuItem {text: qsTr("下移");visible: mainWindow.taskWorkspace.canMoveCatalog(mainWindow.catalogContextItem.kind || "",mainWindow.catalogContextItem.id || "",1);onTriggered: mainWindow.catalogAction("down")}
        DS.MenuSeparator {}
        MenuItem {text: mainWindow.catalogContextItem.archived ? qsTr("取消归档") : qsTr("归档分类");visible: mainWindow.catalogContextItem.kind!=="tag";onTriggered: mainWindow.catalogAction("archive")}
        DS.MenuSeparator {}
        DS.MenuItem {text: qsTr("删除…");destructive:true;onTriggered: mainWindow.catalogAction("delete")}
    }
    Dialog {
        id: catalogDeleteConfirm;parent: mainWindow.contentItem;anchors.centerIn: parent;width: Math.min(460,parent.width-32);modal: true;title: qsTr("删除 %1？").arg(mainWindow.catalogContextItem.title || "");standardButtons: Dialog.Ok | Dialog.Cancel
        contentItem: Label {wrapMode: Text.Wrap;text: mainWindow.catalogContextItem.kind==="tag" ? qsTr("移除标签及 %1 个任务上的标记，任务保留。").arg(mainWindow.taskWorkspace.catalogImpact("tag",mainWindow.catalogContextItem.id || "").tasks) : qsTr("%1 个任务会保留并移出此分类；%2 个二级分类会提升为一级。").arg(mainWindow.taskWorkspace.catalogImpact(mainWindow.catalogContextItem.kind || "",mainWindow.catalogContextItem.id || "").tasks).arg(mainWindow.taskWorkspace.catalogImpact(mainWindow.catalogContextItem.kind || "",mainWindow.catalogContextItem.id || "").children)}
        onAccepted: mainWindow.taskWorkspace.deleteCatalog(mainWindow.catalogContextItem.kind,mainWindow.catalogContextItem.id,mainWindow.catalogContextItem.rowVersion)
    }
    CatalogEditPopup {id: catalogEdit;parent: mainWindow.contentItem;workspace: mainWindow.taskWorkspace;onSaved: function(id){mainWindow.expandCategoryParent(id)}}
    CatalogCreateDialog {
        id: catalogCreate;parent: mainWindow.contentItem;anchors.centerIn: parent;workspace: mainWindow.taskWorkspace
        onCreated: function(kind,id){
            if(catalogCreate.selectAfterCreate)extraFields.applyCreated(kind,id)
            else if(catalogCreate.forManagement){const item=mainWindow.taskWorkspace.categoryTree.concat(mainWindow.taskWorkspace.catalogOf("tag")).find(value=>value.id===id);if(item)organization.choose(item);mainWindow.expandCategoryParent(id)}
            else mainWindow.changeView(kind+":"+id)
        }
    }

    AccountWindow {
        windowChrome: mainWindow.windowChrome
        id: accountWindow
        workspace: mainWindow.taskWorkspace
        transientParent: mainWindow
        onSyncLoginRequested:function(origin,login,password){mainWindow.navigateSafely(function(){editor.close();mainWindow.taskWorkspace.syncLogin(origin,login,password)})}
        onSyncRegisterRequested:function(origin,login,password){mainWindow.navigateSafely(function(){editor.close();mainWindow.taskWorkspace.syncRegister(origin,login,password)})}
        onSyncProfileRequested:function(id){mainWindow.navigateSafely(function(){editor.close();mainWindow.taskWorkspace.syncOpenProfile(id)})}
        onSyncResolveRequested:function(id,decision){mainWindow.navigateSafely(function(){mainWindow.taskWorkspace.syncResolveConflict(id,decision)})}
        onSyncRebuildRequested:mainWindow.navigateSafely(function(){editor.close();mainWindow.taskWorkspace.syncRebuild()})
        onSyncBackupRequested:mainWindow.openTool("data")
        onDismissed: Qt.callLater(function(){if(mainWindow.taskWorkspace.preferences.sidebarCollapsed)accountCompactEntry.forceActiveFocus();else accountEntry.forceActiveFocus()})
    }

    SettingsDialog {
        windowChrome: mainWindow.windowChrome
        updateController: mainWindow.updateController
        id: windowSettings
        transientParent: mainWindow
        onDataRequested: {windowSettings.close();mainWindow.openTool("data")}
        onHelpRequested: {windowSettings.close();helpPanel.open()}
        onAccountRequested: {windowSettings.close();mainWindow.openTool("account")}
        onCalendarVisibilityRequested: function(visible){if(visible)mainWindow.taskWorkspace.setPreference("desktopCalendarVisible",true);else desktopCalendar.close()}
        workspace: mainWindow.taskWorkspace
        widgetController: mainWindow.widgetController
        startupController: mainWindow.startupController
    }

    Connections {
        target: mainWindow.taskWorkspace
        function onCategoryRelocated(id){mainWindow.expandCategoryParent(id)}
        function onSubtaskCreated(id){
            const parent=mainWindow.taskWorkspace.task(id).parentTaskId
            const drafts=Object.assign({},mainWindow.pendingSubtaskTitles)
            delete drafts[parent];mainWindow.pendingSubtaskTitles=drafts
            if(parent===mainWindow.editorRootId){
                newSubtask.clear();mainWindow.editorTab=1;subtasks.refresh();newSubtask.forceActiveFocus()
            }
        }
        function onOperationFinished(operation, success) {
            if(mainWindow.backgroundNavigation && !mainWindow.taskWorkspace.busy){const action=mainWindow.backgroundNavigation;mainWindow.backgroundNavigation=null;Qt.callLater(function(){mainWindow.navigateSafely(action)})}
            if(operation==="complete"){if(!success && mainWindow.completionRow)mainWindow.completionRow.cancelCompletion();mainWindow.completionRow=null}
            if (operation === "create") {
                if(success){newTitle.clear();newTitle.forceActiveFocus()}
                const leave=mainWindow.quickQuitContinuation
                mainWindow.quickQuitContinuation=null
                if(success && leave)Qt.callLater(leave)
                else if(!success && leave)mainWindow.abortQuit()
            }
            if(operation==="createSubtask" && mainWindow.subtaskQuitContinuation){
                const leave=mainWindow.subtaskQuitContinuation
                mainWindow.subtaskQuitContinuation=null
                if(success)Qt.callLater(leave)
                else mainWindow.quitChoice=""
            }
            if(operation==="inlineCreate" && mainWindow.editorSaving && mainWindow.newInlineDraft){
                mainWindow.editorSaving=false
                if(success){
                    const action=mainWindow.pendingAction;mainWindow.pendingAction=null
                    mainWindow.newInlineDraft=false;++mainWindow.inlineDraftGeneration;mainWindow.draftDirty=false;editor.close()
                    if(action)action();else taskList.forceActiveFocus()
                }else{mainWindow.pendingAction=null;mainWindow.editorSaveError=true;if(quickEditor.editing)quickEditor.focusTitle();else editTitle.forceActiveFocus()}
            }
            if (operation === "save" && mainWindow.editorSaving && mainWindow.editId===editorSession.savingTaskId) {
                mainWindow.editorSaving=false
                if (success) {
                    mainWindow.editVersion = mainWindow.taskWorkspace.task(mainWindow.editId).rowVersion
                    mainWindow.draftDirty = false
                    const item=mainWindow.taskWorkspace.task(mainWindow.editId)
                    if(editor.visible && mainWindow.editorReturnTaskId && item.parentTaskId===mainWindow.editorReturnTaskId && !mainWindow.pendingAction){const parentId=mainWindow.editorReturnTaskId;mainWindow.loadEditor(parentId);mainWindow.editorTab=1;subtasks.refresh()}else editor.close()
                    const action = mainWindow.pendingAction
                    mainWindow.pendingAction = null
                    if (action) action()
                } else {mainWindow.pendingAction = null;mainWindow.editorSaveError=true;if(mainWindow.forceQuit)mainWindow.abortQuit();if(quickEditor.editing)quickEditor.focusTitle()}
            }
        }
    }
    DesktopCalendarWindow {
        id: desktopCalendar
        workspace: mainWindow.taskWorkspace
        onOpenTask: function(taskId){mainWindow.showNormal();mainWindow.requestActivate();mainWindow.openEditor(taskId)}
        onTaskAction:function(taskId,action){mainWindow.runCalendarTaskAction(taskId,action)}
        onTimeMoveRequested:function(id,version,date,minute,edge){mainWindow.moveCalendarTask(id,version,"",date,minute,edge)}
        onTimeRangeRequested:function(id,version,range){mainWindow.assignCalendarRange(id,version,range)}
        onDateMoveRequested:function(id,version,from,date,edge){mainWindow.moveCalendarTask(id,version,from,date,-1,edge)}
        onCompleteTask:function(id,version,action){mainWindow.changeCalendarTaskState(id,version,action)}
    }
    WidgetWindow {
        id: taskWidget
        controller: mainWindow.widgetController
        workspace: mainWindow.taskWorkspace
        onOpenTaskRequested:function(taskId){mainWindow.showNormal();mainWindow.requestActivate();mainWindow.openEditor(taskId)}
        onOpenMainRequested: {mainWindow.showNormal();mainWindow.requestActivate()}
        onSettingsRequested: {mainWindow.showNormal();mainWindow.requestActivate();mainWindow.openTool("settings")}
        onReminderHistoryRequested:mainWindow.openTool("notifications")
        onExitBlocked:mainWindow.abortQuit()
    }
    ReminderInbox {
        id:mainReminderInbox;objectName:"mainReminderInbox";parent:mainWindow.contentItem
        workspace:mainWindow.taskWorkspace
        onOpenTask:function(id){close();mainWindow.openEditor(id)}
        onHistoryRequested:mainWindow.openTool("notifications")
    }
    Window {
        id:reminderPopup;objectName:"reminderPopup"
        title:qsTr("Daymark 待办提醒")
        flags:Qt.Tool | Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint
        transientParent:null
        color:Theme.content
        readonly property var alert:mainWindow.taskWorkspace.reminderAlerts.length ? mainWindow.taskWorkspace.reminderAlerts[0] : ({})
        readonly property rect workArea:mainWindow.taskWorkspace.reminderPopupArea()
        property string localError:""
        property bool completing:false
        width:Math.min(420*Theme.scale,workArea.width-24)
        height:Math.min(reminderBody.implicitHeight+24,workArea.height-24)
        x:workArea.x+workArea.width-width-12;y:workArea.y+workArea.height-height-12
        visible:mainWindow.taskWorkspace.preferences.reminderPopups && !mainWindow.taskWorkspace.reminderInboxActive && mainWindow.taskWorkspace.pendingReminderCount>0
        onAlertChanged:localError=""
        function dismiss(delay){if(!mainWindow.taskWorkspace.acknowledgeReminder(alert.key || "",delay))localError=mainWindow.taskWorkspace.errorText || qsTr("未能保存，请重试。")}
        onClosing:function(close){close.accepted=false;dismiss(0)}
        Shortcut {sequence:"Escape";enabled:reminderPopup.active;onActivated:reminderPopup.dismiss(0)}
        Connections {
            target:mainWindow.taskWorkspace
            function onOperationFinished(operation,success){if(operation==="complete" && reminderPopup.completing){reminderPopup.completing=false;if(!success)reminderPopup.localError=mainWindow.taskWorkspace.errorText}}
        }
        Rectangle {anchors.fill:parent;color:"transparent";border.color:Theme.separator;border.width:1;radius:Theme.panelRadius}
        Control {
            anchors.fill:parent;padding:12
            palette.window:Theme.content;palette.windowText:Theme.text;palette.text:Theme.text
            palette.button:Theme.sidebar;palette.buttonText:Theme.text;palette.highlight:Theme.accent
            contentItem:ScrollView {
            contentWidth:availableWidth;clip:true
            ColumnLayout {
                id:reminderBody;width:parent.width;spacing:Theme.fieldGap
                RowLayout {
                    Layout.fillWidth:true
                    AppIcon {name:"bell";ink:Theme.accent}
                    Label {Layout.fillWidth:true;text:qsTr("待办提醒");font.pixelSize:Theme.sectionSize}
                    Label {text:mainWindow.taskWorkspace.pendingReminderCount>1 ? qsTr("还有 %1 项").arg(mainWindow.taskWorkspace.pendingReminderCount-1) : "";color:Theme.secondary}
                }
                Label {objectName:"reminderPopupTitle";Layout.fillWidth:true;text:reminderPopup.alert.title || "";textFormat:Text.PlainText;font.pixelSize:Theme.listTitleSize;wrapMode:Text.Wrap;Accessible.name:text}
                Label {Layout.fillWidth:true;text:mainWindow.taskWorkspace.localReminder(reminderPopup.alert.occurrenceAt || "");color:Theme.secondary;font.pixelSize:Theme.captionSize;wrapMode:Text.Wrap}
                Label {Layout.fillWidth:true;visible:reminderPopup.localError.length>0;text:reminderPopup.localError;color:Theme.danger;wrapMode:Text.Wrap;Accessible.name:text}
                RowLayout {
                    Layout.fillWidth:true;spacing:4
                    Button {flat:true;objectName:"reminderPopupOpen";text:qsTr("查看");onClicked:{mainWindow.showNormal();mainWindow.requestActivate();mainWindow.openEditor(reminderPopup.alert.taskId)}}
                    Item {Layout.fillWidth:true}
                    Button {flat:true;objectName:"reminderPopupComplete";text:qsTr("完成");enabled:!mainWindow.taskWorkspace.busy && !reminderPopup.completing;onClicked:{reminderPopup.localError="";reminderPopup.completing=mainWindow.taskWorkspace.changeState(reminderPopup.alert.taskId,reminderPopup.alert.rowVersion,"complete");if(!reminderPopup.completing)reminderPopup.localError=mainWindow.taskWorkspace.errorText || qsTr("任务已变化，请重试。")}}
                }
                RowLayout {
                    Layout.fillWidth:true;spacing:4
                    Button {flat:true;objectName:"reminderPopupDismiss";text:qsTr("关闭");onClicked:reminderPopup.dismiss(0)}
                    Item {Layout.fillWidth:true}
                    Button {flat:true;objectName:"reminderPopupSnooze";text:qsTr("延后10分钟");onClicked:reminderPopup.dismiss(10)}
                }
            }
            }
        }
    }
    StyleGallery {id: styleGallery;parent: mainWindow.contentItem;anchors.centerIn: parent}
    Connections {target: mainWindow.taskWorkspace.tasks;function onCountChanged(){taskSelection.prune()}}
    Connections {
        target:mainWindow.taskWorkspace
        function onOperationFinished(operation,success){
            if(operation!=="batch" || !mainWindow.pendingImportantSelection.length)return;
            if(success)taskSelection.items=taskSelection.items.map(item=>mainWindow.pendingImportantSelection.some(old=>old.taskId===item.taskId && old.rowVersion===item.rowVersion) ? {taskId:item.taskId,rowVersion:mainWindow.taskWorkspace.task(item.taskId).rowVersion} : item);
            mainWindow.pendingImportantSelection=[];
        }
    }
    DS.Menu {
        id: batchContextMenu;objectName: "batchTaskContext"
        MenuItem {objectName: "batchMenuSummary";text: qsTr("已选 %1 项").arg(mainWindow.batchSelection.length);enabled: false}
        DS.MenuSeparator {}
        MenuItem {objectName: "batchMenuComplete";text: qsTr("完成 %1 项任务…").arg(mainWindow.batchSelection.length);visible: mainWindow.selectionHasStatus("OPEN");onTriggered: mainWindow.openBatchAction(0)}
        MenuItem {objectName: "batchMenuReopen";text: qsTr("重新打开 %1 项任务…").arg(mainWindow.batchSelection.length);visible: mainWindow.selectionHasStatus("COMPLETED");onTriggered: mainWindow.openBatchAction(4)}
        DS.MenuSeparator {}
        MenuItem {objectName: "batchMenuCategory";text: qsTr("移动到分类…");onTriggered: mainWindow.openBatchAction(1)}
        MenuItem {text: qsTr("修改开始日期…");visible: mainWindow.selectionHasStatus("OPEN");onTriggered: mainWindow.openBatchAction(2)}
        MenuItem {text: qsTr("替换标签…");onTriggered: mainWindow.openBatchAction(3)}
        DS.MenuItem {text:qsTr("切换特别关注");shortcutText:Qt.platform.os==="osx" ? "⇧⌘F" : "Ctrl+Shift+F";onTriggered:mainWindow.toggleImportant()}
        DS.MenuSeparator {}
        DS.MenuItem {objectName:"batchMenuDelete";text:qsTr("删除 %1 项任务…").arg(mainWindow.batchSelection.length);destructive:true;onTriggered:mainWindow.openBatchAction(5)}
    }
    Dialog {
        id: purgeConfirm;objectName:"purgeTaskDialog";parent:mainWindow.contentItem;anchors.centerIn:parent
        property var selection: []
        property string sourceProfile: ""
        property bool attempted:false
        readonly property int affectedCount:mainWindow.taskWorkspace.batchImpact(selection,"purge")
        readonly property bool serverAvailable:mainWindow.taskWorkspace.syncState.purge_supported===true && mainWindow.taskWorkspace.syncState.authenticated===true
        readonly property bool accountProfile:mainWindow.taskWorkspace.syncState.mode==="ACCOUNT"
        readonly property string scopeHint:alsoServer.checked ? qsTr("会同步移除其他设备上的任务，连接后执行。") : !serverAvailable ? mainWindow.taskWorkspace.syncState.authenticated===true ? qsTr("当前服务暂不支持同步删除，服务器副本保留。") : qsTr("登录后，可选择同步删除服务器副本。") : qsTr("仅从本机列表移除，服务器副本和同步记录保留。")
        title:qsTr("彻底删除 %1 项任务？").arg(affectedCount)
        modal:true;closePolicy:Popup.NoAutoClose
        width:Math.min(320*Theme.scale,parent.width-32);height:Math.min(implicitHeight,parent.height-32)
        padding:20*Theme.scale;spacing:0;header:null;footer:null
        background:Rectangle {color:Theme.content;radius:10*Theme.scale;antialiasing:true;border.width:1;border.color:Theme.separator}
        function showSelection(){mainWindow.navigateSafely(function(){purgeConfirm.selection=mainWindow.batchSelection.slice();purgeConfirm.sourceProfile=mainWindow.taskWorkspace.databasePath;purgeConfirm.attempted=false;onlyDevice.checked=true;purgeConfirm.open()})}
        onOpened:cancelPurge.forceActiveFocus()
        Shortcut {sequence:"Escape";enabled:purgeConfirm.visible && !mainWindow.taskWorkspace.busy;onActivated:purgeConfirm.close()}
        component ScopeRadio: RadioButton {
            id:scopeOption
            padding:0;spacing:8*Theme.scale
            implicitHeight:Math.max(24*Theme.scale,contentItem.implicitHeight+4*Theme.scale)
            contentItem:Text {text:scopeOption.text;textFormat:Text.PlainText;font:scopeOption.font;color:scopeOption.enabled?Theme.text:Theme.disabledText;leftPadding:scopeOption.indicator.width+scopeOption.spacing;wrapMode:Text.Wrap;verticalAlignment:Text.AlignVCenter}
            indicator:Rectangle {
                implicitWidth:14*Theme.scale;implicitHeight:14*Theme.scale
                x:scopeOption.leftPadding;y:(scopeOption.height-height)/2;radius:width/2;antialiasing:true
                color:Theme.content;border.width:scopeOption.activeFocus?2:1
                border.color:scopeOption.enabled?Theme.secondary:Theme.separator
                Rectangle {anchors.centerIn:parent;width:6*Theme.scale;height:width;radius:width/2;antialiasing:true;visible:scopeOption.checked;color:Theme.text}
            }
        }
        FontMetrics {id:purgeHintMetrics;font:purgeHint.font}
        contentItem:ScrollView {
            id:purgeScroll;implicitHeight:purgeFields.implicitHeight;clip:true
            ColumnLayout {
                id:purgeFields;width:purgeScroll.availableWidth;spacing:0
                Image {
                    Layout.alignment:Qt.AlignHCenter;Layout.preferredWidth:Math.min(52,36*Theme.scale);Layout.preferredHeight:Layout.preferredWidth
                    Layout.bottomMargin:10*Theme.scale
                    source:purgeConfirm.visible ? "qrc:/daymark/icons/daymark-256.png" : ""
                    fillMode:Image.PreserveAspectFit;smooth:true;Accessible.ignored:true
                }
                Label {Layout.fillWidth:true;Layout.bottomMargin:6*Theme.scale;text:purgeConfirm.title;font.pixelSize:Theme.panelTitleSize;font.weight:Font.DemiBold;horizontalAlignment:Text.AlignHCenter;wrapMode:Text.Wrap}
                Label {Layout.fillWidth:true;Layout.bottomMargin:14*Theme.scale;text:qsTr("包括已删除的子任务。此操作不可撤销，已有备份不受影响。");horizontalAlignment:Text.AlignHCenter;wrapMode:Text.Wrap}
                ButtonGroup {id:purgeScope}
                ScopeRadio {id:onlyDevice;objectName:"purgeOnlyDevice";Layout.fillWidth:true;ButtonGroup.group:purgeScope;text:qsTr("仅从此设备移除");checked:true}
                ScopeRadio {id:alsoServer;objectName:"purgeAlsoServer";Layout.fillWidth:true;ButtonGroup.group:purgeScope;text:qsTr("同时从服务器删除");enabled:purgeConfirm.serverAvailable}
                Item {visible:false
                Label {id:deviceScopeHint;visible:false;width:purgeHint.width;wrapMode:Text.Wrap;font:purgeHint.font;text:qsTr("仅从本机列表移除，服务器副本和同步记录保留。")}
                Label {id:serverScopeHint;visible:false;width:purgeHint.width;wrapMode:Text.Wrap;font:purgeHint.font;text:qsTr("会同步移除其他设备上的任务，连接后执行。")}
                Label {id:unavailableScopeHint;visible:false;width:purgeHint.width;wrapMode:Text.Wrap;font:purgeHint.font;text:qsTr("当前服务暂不支持同步删除，服务器副本保留。")}
                }
                Label {id:purgeHint;Layout.fillWidth:true;Layout.minimumHeight:Math.max(2*Math.ceil(purgeHintMetrics.height),deviceScopeHint.implicitHeight,serverScopeHint.implicitHeight,unavailableScopeHint.implicitHeight);Layout.preferredHeight:Layout.minimumHeight;Layout.topMargin:6*Theme.scale;wrapMode:Text.Wrap;font.pixelSize:Theme.captionSize;color:Theme.secondary;text:purgeConfirm.scopeHint}
                Label {Layout.fillWidth:true;Layout.topMargin:8*Theme.scale;wrapMode:Text.Wrap;color:Theme.danger;visible:purgeConfirm.attempted && text.length>0;text:mainWindow.taskWorkspace.errorText}
                RowLayout {
                    Layout.fillWidth:true;Layout.topMargin:16*Theme.scale;spacing:8*Theme.scale
                    Button {id:cancelPurge;objectName:"cancelPurgeTasks";Layout.fillWidth:true;Layout.preferredWidth:1;text:qsTr("取消");enabled:!mainWindow.taskWorkspace.busy;onClicked:purgeConfirm.close()}
                    Button {objectName:"confirmPurgeTasks";Layout.fillWidth:true;Layout.preferredWidth:1;text:alsoServer.checked || !purgeConfirm.accountProfile ? qsTr("删除") : qsTr("移除");palette.buttonText:Theme.danger;enabled:!mainWindow.taskWorkspace.busy && purgeConfirm.selection.length>0 && purgeConfirm.sourceProfile===mainWindow.taskWorkspace.databasePath && (!alsoServer.checked || purgeConfirm.serverAvailable);onClicked:{purgeConfirm.attempted=true;mainWindow.taskWorkspace.purgeTasks(purgeConfirm.selection,alsoServer.checked)}}
                }
            }
        }
        Connections {target:mainWindow.taskWorkspace;function onOperationFinished(operation,success){if(operation==="purge" && success){purgeConfirm.close();mainWindow.clearTaskSelection()}}}
    }
    DS.Menu {
        id:trashContextMenu;objectName:"trashTaskContext"
        MenuItem {objectName:"trashMenuSummary";text:qsTr("已选 %1 项").arg(mainWindow.batchSelection.length);visible:mainWindow.batchSelection.length>1;enabled:false}
        DS.MenuSeparator {groupEnabled:mainWindow.batchSelection.length>1}
        MenuItem {objectName:"trashMenuRestore";text:mainWindow.batchSelection.length>1 ? qsTr("恢复所选 %1 项任务…").arg(mainWindow.batchSelection.length) : qsTr("恢复任务");enabled:mainWindow.batchSelection.length>0 && !mainWindow.taskWorkspace.busy;onTriggered: {if(mainWindow.batchSelection.length>1)mainWindow.openBatchAction(6);else mainWindow.taskWorkspace.batchTasks(mainWindow.batchSelection.slice(),"restore","")}}
        DS.MenuSeparator {}
        DS.MenuItem {objectName:"trashMenuPurge";text:qsTr("彻底删除…");destructive:true;enabled:mainWindow.batchSelection.length>0 && !mainWindow.taskWorkspace.busy;onTriggered:purgeConfirm.showSelection()}
    }
    BatchTaskDialog {id: batchDialog;parent: mainWindow.contentItem;anchors.centerIn: parent;workspace: mainWindow.taskWorkspace;onCommitted: mainWindow.clearTaskSelection()}
    DataToolsDialog { id: dataTools; parent: mainWindow.contentItem; anchors.centerIn: parent; workspace: mainWindow.taskWorkspace }
    DatePickerDialog {id: datePicker;objectName: "taskDatePicker";parent: mainWindow.contentItem;anchors.centerIn: parent;workspace: mainWindow.taskWorkspace;onRejected: mainWindow.pendingNavigationMove=({});onDateSelected: function(date,field){if(field==="upcoming")mainWindow.commitNavigationMove(date);else if(field==="start")startDate.text=date;else deadline.text=date}}
    Dialog {
        id: firstClose
        parent: mainWindow.contentItem
        anchors.centerIn: parent
        title: qsTr("Daymark 将继续在托盘运行")
        width: Math.min(460,mainWindow.width-40)
        height: Math.min(implicitHeight,mainWindow.contentItem.height-40)
        modal: true
        closePolicy: Popup.NoAutoClose
        contentItem: Label {wrapMode: Text.Wrap;text: qsTr("关闭主窗口后，提醒和桌面组件仍会运行。可从托盘打开主窗或退出；设置中可改为关闭即退出。")}
        footer: DialogButtonBox {Button {text: qsTr("知道了，隐藏主窗口");onClicked: {if(mainWindow.taskWorkspace.setPreference("closeNoticeSeen",true)){firstClose.close();mainWindow.hide()}}}}
    }
    Dialog {
        id: confirmToday
        parent: mainWindow.contentItem
        anchors.centerIn: parent
        title: qsTr("将未来任务加入今天？")
        width: Math.min(460,mainWindow.width-40)
        height: Math.min(implicitHeight,mainWindow.contentItem.height-40)
        modal: true
        standardButtons: Dialog.Ok|Dialog.Cancel
        contentItem: Label {wrapMode: Text.Wrap;text: qsTr("开始日期将从 %1 调整为今天，结束日期保持不变。").arg(mainWindow.todayTarget.startOn || "")}
        onAccepted: mainWindow.applyToday()
    }
    Dialog {
        id:quitDraftConfirm
        objectName:"quitDraftConfirm"
        title:qsTr("退出前处理未保存的内容")
        width:Math.min(440*Theme.scale,mainWindow.width-32)
        modal:true
        closePolicy:Popup.NoAutoClose
        contentItem:Label {
            text:qsTr("主窗口或小窗中还有正在填写的内容。请选择保存后退出，或放弃这些修改。")
            wrapMode:Text.Wrap
        }
        footer:ActionBar {
            Button {id:continueUsing;text:qsTr("继续使用");onClicked:quitDraftConfirm.reject()}
            Button {
                text:qsTr("放弃修改并退出")
                onClicked:{
                    mainWindow.quitChoice="discard"
                    mainWindow.quickQuitContinuation=null
                    mainWindow.subtaskQuitContinuation=null
                    mainWindow.pendingSubtaskTitles=({})
                    newSubtask.clear()
                    if(mainWindow.newInlineDraft)mainWindow.cancelInlineDraft()
                    mainWindow.draftDirty=false
                    editor.close()
                    newTitle.clear()
                    taskWidget.discardForExit()
                    quitDraftConfirm.close()
                    mainWindow.close()
                }
            }
            Button {
                text:qsTr("保存并退出");highlighted:true
                onClicked:{mainWindow.quitChoice="save";quitDraftConfirm.close();mainWindow.close()}
            }
        }
        onOpened:continueUsing.forceActiveFocus()
        onRejected:{mainWindow.quitChoice="";mainWindow.forceQuit=false}
        Shortcut {sequence:"Escape";enabled:quitDraftConfirm.visible;onActivated:quitDraftConfirm.reject()}
    }
    onClosing: function(close) {
        const updating=updateCloseIntent
        updateCloseIntent=false
        if(updateController)updateController.cancelRestart()
        const retryClose=function(){if(updating){mainWindow.updateCloseIntent=true;mainWindow.forceQuit=true}mainWindow.close()}
        if(inspectorPicker.active){close.accepted=false;inspectorPicker.close();return}
        if (taskWorkspace.busy) { close.accepted = false; return }
        if(forceQuit && !updating && !quitChoice &&
           (draftDirty || newTitle.text.trim().length>0 || hasSubtaskDrafts || taskWidget.hasUnsavedWork)){
            close.accepted=false
            quitDraftConfirm.open()
            return
        }
        if ((forceQuit || updating) && taskWidget.protectClose(retryClose)) {
            close.accepted=false
            return
        }
        if((forceQuit || updating) && newTitle.text.trim().length){
            close.accepted=false
            if(newTitle.inputMethodComposing){newTitle.forceActiveFocus();return}
            quickQuitContinuation=retryClose
            if(!taskWorkspace.createTask(newTitle.text,mainTimePreview.ignored,mainTimePreview.overrides))
                quickQuitContinuation=null
            return
        }
        if((forceQuit || updating) && hasSubtaskDrafts && !draftDirty){
            close.accepted=false
            if(newSubtask.inputMethodComposing){newSubtask.forceActiveFocus();return}
            const parent=newSubtask.text.trim().length ? editorRootId :
                Object.keys(pendingSubtaskTitles).find(id=>pendingSubtaskTitles[id].trim().length>0)
            const text=parent===editorRootId && newSubtask.text.trim().length ?
                newSubtask.text : pendingSubtaskTitles[parent]
            subtaskQuitContinuation=retryClose
            if(!taskWorkspace.createSubtask(text,parent)){
                subtaskQuitContinuation=null
                quitChoice=""
            }
            return
        }
        if(newInlineDraft && inlineDraftFingerprint()===inlineTemplate)cancelInlineDraft()
        if(catalogEdit.visible && catalogEdit.dirty){close.accepted=false;catalogEdit.requestClose();return}
        if(desktopCalendar.protectClose(retryClose)){close.accepted=false;return}
        if(calendarPanel.protectClose(retryClose)){close.accepted=false;return}
        if (organization.visible && organization.dirty) {close.accepted=false;organization.safely(function(){organization.close();retryClose()});return}
        if (editingActive && draftDirty) {
            close.accepted = false
            navigateSafely(retryClose)
        } else if (!forceQuit && widgetController.trayAvailable && widgetController.closeToTray) {
            close.accepted = false
            if(!taskWorkspace.preferences.closeNoticeSeen)firstClose.open();else mainWindow.hide()
        } else {if(updating && updateController)updateController.armRestart();shuttingDown=true;editor.close();Qt.quit()}
    }
}
