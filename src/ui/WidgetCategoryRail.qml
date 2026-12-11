pragma ComponentBehavior: Bound
import QtQuick
import DaymarkStyle as DS
import QtQuick.Controls
import QtQuick.Layouts

Control {
    id:root
    required property TaskWorkspace workspace
    property bool blocked:false
    property bool draggingTask:false
    property bool menuOpen:false
    property var categoryDrag:null
    property point categoryDragPoint:Qt.point(0,0)
    property bool expandedBeforeDrag:false
    property bool finishingCategoryDrag:false
    readonly property bool categoryDragging:categoryDrag!==null
    function finishCategoryDrag(commit){
        if(!categoryDrag || finishingCategoryDrag)return
        finishingCategoryDrag=true
        if(commit)categoryProxy.Drag.drop();else categoryProxy.Drag.cancel()
        categoryDrag=null;transientExpanded=expandedBeforeDrag;finishingCategoryDrag=false
    }
    Item {
        id:categoryProxy;z:100;width:Math.max(100,root.width);height:Theme.controlHeight
        x:root.categoryDragPoint.x;y:root.categoryDragPoint.y
        Drag.active:root.categoryDragging;Drag.source:categoryProxy;Drag.keys:["daymark-widget-category"];Drag.supportedActions:Qt.MoveAction
        Rectangle {anchors.fill:parent;visible:root.categoryDragging;color:Theme.content;radius:Theme.controlRadius;border.color:Theme.accent
            Label {anchors.fill:parent;anchors.margins:4;elide:Text.ElideRight;text:root.categoryDrag?root.categoryDrag.title:""}}
    }
    Timer {interval:30;repeat:true;running:root.categoryDragging;onTriggered:{const at=root.mapToItem(categories,root.categoryDragPoint.x,root.categoryDragPoint.y);if(at.y<24)categories.contentY=Math.max(categories.originY,categories.contentY-8);else if(at.y>categories.height-24)categories.contentY=Math.min(Math.max(categories.originY,categories.originY+categories.contentHeight-categories.height),categories.contentY+8)}}

    property bool transientExpanded:false
    readonly property bool pinned:!!workspace.preferences.widgetCategoryRailPinned
    readonly property bool expanded:pinned || transientExpanded
    readonly property bool focusWithin:{
        let item=root.Window.window ? root.Window.window.activeFocusItem : null
        while(item){if(item===root)return true;item=item.parent}
        return false
    }
    signal dismissRequested()
    function abbreviation(value){
        const text=(value || "").trim()
        const latin=text.match(/^[A-Za-z0-9]{1,2}/)
        return latin ? latin[0].toUpperCase() : Array.from(text).slice(0,1).join("")
    }
    property Item peekEntry:null
    property Item pendingPeek:null
    function requestPeek(item){
        if(expanded || blocked)return
        pendingPeek=item
        closeDelay.stop()
        openDelay.restart()
    }
    function cancelPeek(){openDelay.stop();pendingPeek=null;peekEntry=null}
    Timer {id:openDelay;interval:200;onTriggered:if(root.pendingPeek && (root.pendingPeek.hovered || root.pendingPeek.activeFocus))root.peekEntry=root.pendingPeek}
    Timer {id:closeDelay;interval:350;onTriggered:{
        if(root.menuOpen || root.draggingTask || peekButton.hovered || peekButton.activeFocus || (root.peekEntry && (root.peekEntry.hovered || root.peekEntry.activeFocus)))return
        root.cancelPeek()
    }}
    onDraggingTaskChanged:if(!draggingTask)closeDelay.restart()
    onMenuOpenChanged:if(!menuOpen)closeDelay.restart()
    onBlockedChanged:if(blocked){finishCategoryDrag(false);cancelPeek()}
    onVisibleChanged:if(!visible){cancelPeek();transientExpanded=false}
    onExpandedChanged:cancelPeek()
    Keys.onEscapePressed:{finishCategoryDrag(false);cancelPeek();transientExpanded=false;dismissRequested()}
    Connections {target:root.workspace;function onWidgetBrowseChanged(){root.finishCategoryDrag(false);root.cancelPeek()}}

    // Lives outside the clipped list, but stays inside the existing native window.
    TextMetrics {id:peekMetrics;text:peekButton.text;font.pixelSize:Theme.captionSize;font.weight:peekButton.checked ? Font.DemiBold : Font.Normal}
    Entry {
        id:peekButton;objectName:"widgetCategoryPeek"
        parent:root
        extension:true
        z:20
        visible:!root.expanded && !!root.peekEntry && !root.blocked
        x:root.padding
        y:root.peekEntry ? root.peekEntry.mapToItem(root,0,0).y : 0
        width:Math.max(1,Math.min(Math.max(root.width-2*root.padding,peekMetrics.advanceWidth+24*Theme.scale),192*Theme.scale,(root.parent ? root.parent.width-root.x : root.width)-root.padding-8))
        height:root.peekEntry ? root.peekEntry.height : 32
        text:root.peekEntry ? root.peekEntry.text : ""
        fullPath:root.peekEntry ? root.peekEntry.fullPath : ""
        category:root.peekEntry ? root.peekEntry.category : null
        contextKey:root.peekEntry ? root.peekEntry.contextKey : ""
        symbol:root.peekEntry ? root.peekEntry.symbol : ""
        checked:root.peekEntry ? root.peekEntry.checked : false
        categoryMarker:root.peekEntry ? root.peekEntry.categoryMarker : "transparent"
        onClicked:{if(contextKey)root.contextRequested(contextKey);root.cancelPeek();root.dismissRequested()}
    }

    property bool suppressHints: false
    property real dividerOpacity:1
    signal contextRequested(string key)
    signal categoriesRequested()
    signal orderMenuRequested(var category, Item anchor, point position)
    signal reorderRequested(var category, int direction)
    signal dropBrowseRequested()
    signal taskMoved(string destination)
    signal detachRequested(string id,real version,string context,string profile)
    signal dropError(string message)
    padding:6
    background:Rectangle {color:root.expanded ? Theme.content : "transparent";radius:Theme.controlRadius; border.width:root.expanded?1:0;border.color:Theme.detailDivider; Rectangle {anchors.right:parent.right;anchors.top:parent.top;anchors.bottom:parent.bottom;anchors.topMargin:8;anchors.bottomMargin:8;width:1;color:Theme.detailDivider;opacity:root.dividerOpacity}}
    function chooseContext(key){contextRequested(key);if(!pinned){transientExpanded=false;cancelPeek();dismissRequested()}}
    function focusCategories(){allCategories.forceActiveFocus()}
    function focusCategory(key) {
        const index=categories.model.findIndex(item=>item.key===key)
        if(index<0){focusCategories();return}
        categories.currentIndex=index
        categories.positionViewAtIndex(index,ListView.Contain)
        categories.forceActiveFocus(Qt.TabFocusReason)
        Qt.callLater(function(){if(categories.activeFocus && categories.currentItem)categories.currentItem.forceActiveFocus(Qt.TabFocusReason)})
    }
    function focusStep(step){
        const count=categories.count
        const current=today.activeFocus ? -1 : allCategories.activeFocus ? count : categories.currentIndex
        const next=(current+1+step+count+2)%(count+2)-1
        if(next<0)today.forceActiveFocus(Qt.TabFocusReason)
        else if(next===count)allCategories.forceActiveFocus(Qt.TabFocusReason)
        else focusCategory(categories.model[next].key)
    }
    component Entry:ToolButton {
        id:entry
        property bool extension:false
        readonly property bool showName:root.expanded || extension
        property string symbol: ""
        property color categoryMarker: "transparent"
        property string fullPath:text
        property string contextKey:""
        property bool dropBrowse:false
        property var category:null
        Accessible.selected:checked
        Layout.fillWidth:true;Layout.minimumWidth:0
        padding:6
        implicitHeight:Math.max(32,Theme.captionSize+16)
        background:Rectangle {
            radius:4
            color:entry.down?Theme.pressed:entry.checked?Theme.navigationSelection:entry.extension?Theme.content:entry.hovered?Theme.hover:"transparent"
            border.width:entry.visualFocus || entry.extension?1:0
            border.color:entry.visualFocus ? Theme.accent : Theme.detailDivider
            Rectangle {
                anchors.left: parent.left
                anchors.leftMargin: 1
                anchors.verticalCenter: parent.verticalCenter
                width: 2; height: Math.max(10,entry.height-16); radius: 1
                color: entry.categoryMarker.a>0 ? entry.categoryMarker : Theme.secondary
                visible: entry.categoryMarker.a>0 || (!!entry.category && entry.category.depth>0)
            }
        }
        onHoveredChanged:if(hovered){closeDelay.stop();if(!extension)root.requestPeek(entry)}else closeDelay.restart()
        onActiveFocusChanged:if(activeFocus && !extension){root.peekEntry=entry}else closeDelay.restart()
        contentItem:RowLayout {
            spacing:5
            Label {
                visible:!entry.showName && !!entry.category
                text:root.abbreviation(entry.text)
                Layout.fillWidth:true
                horizontalAlignment:Text.AlignHCenter
                font.pixelSize:Theme.captionSize
                font.weight:entry.checked ? Font.DemiBold : Font.Normal
                color:Theme.text
            }
            AppIcon {visible:entry.symbol.length>0;name:entry.symbol;Layout.preferredWidth:14*Theme.scale;Layout.preferredHeight:14*Theme.scale;ink:entry.checked?Theme.accent:Theme.secondary}
            CategoryNameLabel {
                objectName: "widgetCategoryName"
                visible:entry.showName
                text: entry.text
                fullPath: entry.fullPath
                hintEnabled: !!entry.category
                hintBlocked: entry.down || root.suppressHints || categories.moving
                font.pixelSize: Theme.captionSize
                font.weight: entry.checked ? Font.DemiBold : Font.Normal
                color: Theme.text
            }
        }
        Keys.onUpPressed:function(event){if(entry.category && (event.modifiers & Qt.AltModifier))root.reorderRequested(entry.category,-1);else root.focusStep(-1)}
        Keys.onDownPressed:function(event){if(entry.category && (event.modifiers & Qt.AltModifier))root.reorderRequested(entry.category,1);else root.focusStep(1)}
        Keys.onReturnPressed:clicked()
        TapHandler {
            acceptedButtons:Qt.RightButton
            enabled:!!entry.category && entry.enabled && entry.extension
            onTapped:function(point){root.orderMenuRequested(entry.category,entry,point.position)}
        }
        TaskDragGesture {
            objectName:"widgetCategoryGesture-"+(entry.category?entry.category.key:"")
            anchors.fill:parent;enabled:!!entry.category && !entry.extension && !root.blocked && !root.draggingTask
            entry:entry.category || ({})
            dragDistance:root.workspace.dragDistance
            onActivated:entry.clicked()
            onContextRequested:function(position){root.orderMenuRequested(entry.category,entry,position)}
            onDragStarted:function(value,source,origin){root.expandedBeforeDrag=root.transientExpanded;root.categoryDrag=Object.assign({profile:root.workspace.widgetProfileToken},entry.category);root.transientExpanded=true;root.categoryDragPoint=source.mapToItem(root,origin.x,origin.y)}
            onDragMoved:function(source,position){root.categoryDragPoint=source.mapToItem(root,position.x,position.y)}
            onDragEnded:function(commit){root.finishCategoryDrag(commit)}
        }
        DropArea {
            id:categoryTarget;anchors.fill:parent;keys:["daymark-widget-category"]
            property bool after:false
            readonly property bool allowed:root.categoryDrag && entry.category && root.categoryDrag.profile===root.workspace.widgetProfileToken && root.categoryDrag.key!==entry.category.key && root.categoryDrag.kind===entry.category.kind && root.categoryDrag.parentId===entry.category.parentId
            onPositionChanged:function(drag){after=drag.y>height/2}
            onDropped:function(drop){if(!allowed){drop.accepted=false;return}if(root.workspace.dropWidgetCategory(root.categoryDrag.key,root.categoryDrag.rowVersion,entry.category.key,entry.category.rowVersion,after,root.categoryDrag.profile))drop.acceptProposedAction();else root.dropError(root.workspace.errorText || qsTr("分类已变化，请重新拖动。"))}
        }
        Rectangle {height:2;width:parent.width;y:categoryTarget.after?parent.height-2:0;color:Theme.accent;visible:categoryTarget.containsDrag && categoryTarget.allowed}
        DS.ToolTip {contextualFeedback:true;delay:0;visible:categoryTarget.containsDrag && !categoryTarget.allowed;text:qsTr("只能调整同级分类的顺序，不改变所属层级。")}
        WidgetCategoryDropTarget {
            visible:entry.contextKey.length>0 || entry.dropBrowse
            workspace:root.workspace;contextKey:entry.contextKey;destinationName:entry.fullPath
            blocked:root.blocked;browseOnly:entry.dropBrowse
            onContainsDragChanged:if(containsDrag){if(!entry.extension)root.peekEntry=entry;closeDelay.stop()}else closeDelay.restart()
            onBrowseRequested:root.dropBrowseRequested()
            onDetachRequested:function(id,version,context,profile){root.detachRequested(id,version,context,profile)}
            onMoveAccepted:function(destination){root.taskMoved(destination)}
            onErrorReported:function(message){root.dropError(message)}
        }
    }
    contentItem:ColumnLayout {
        spacing:4
        ToolButton {
            objectName:"widgetRailPin";Layout.fillWidth:true
            text:root.expanded ? (root.pinned ? qsTr("自动收起") : qsTr("固定展开")) : "≡"
            Accessible.name:root.pinned ? qsTr("分类自动收起") : qsTr("展开分类")
            onClicked:if(!root.expanded)root.transientExpanded=true;else root.workspace.setPreference("widgetCategoryRailPinned",!root.pinned)
        }
        Entry {id:today;objectName:"widgetBrowseToday";text:qsTr("今天");symbol:"today";checked:root.workspace.widgetContext==="today";enabled:!root.blocked;onClicked:root.chooseContext("today")}
        Label {text:qsTr("分类");opacity:root.expanded?1:0;font.pixelSize:Theme.captionSize;color:Theme.secondary;Layout.leftMargin:6;Layout.topMargin:6}
        Item {
            Layout.fillWidth:true;Layout.fillHeight:true
            ListView {
                id:categories;objectName:"widgetCategoryRailList"
                onContentYChanged:root.cancelPeek()
                anchors.fill:parent;anchors.rightMargin:root.expanded ? Theme.scrollGutter : 0;clip:true;spacing:2
                model:root.workspace.widgetCategories
                DS.ScrollPhysics {target:categories;keyboardNavigationEnabled:false}
                ScrollBar.vertical:ScrollBar {parent:categories.parent;x:categories.width;y:0;width:Theme.scrollGutter;height:categories.height;policy:root.expanded ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff}
                delegate:Entry {
                    required property var modelData
                    required property int index
                    width:categories.width
                    leftPadding:root.expanded ? 6+modelData.depth*8*Theme.scale : 2
                    rightPadding:root.expanded ? 6 : 2
                    objectName:"widgetShortcut-"+modelData.key
                    text:modelData.title;checked:root.workspace.widgetContext===modelData.key
                    fullPath:modelData.path;category:modelData
                    categoryMarker:modelData.colorKey && modelData.colorKey!=="neutral" ? Theme.catalogColor(modelData.colorKey) : "transparent"
                    contextKey:modelData.key
                    Accessible.name:modelData.path
                    enabled:!root.blocked
                    onActiveFocusChanged:if(activeFocus){categories.currentIndex=index;root.peekEntry=this}
                    onClicked:root.chooseContext(modelData.key)
                }
            }
        }
        Entry {id:allCategories;objectName:"widgetRailCategories";text:qsTr("查找分类");symbol:"search";dropBrowse:true;enabled:!root.blocked;onClicked:root.categoriesRequested()}
    }
}
