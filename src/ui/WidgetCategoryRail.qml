pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Shapes
import DaymarkStyle as DS

FocusScope {
    id: rail
    required property TaskWorkspace workspace
    required property int insideWidth
    required property int outsideWidth
    property bool blocked: false
    property bool draggingTask: false
    property bool menuOpen: false
    property bool suppressHints: false
    property bool reduceMotion: false
    readonly property bool pinned: !!workspace.preferences.widgetCategoryRailPinned
    readonly property bool expanded: pinned
    property string peekKey: ""
    property string hoverKey: ""
    property bool holdPeekAfterReorder: false
    property string focusedKey: ""
    readonly property bool peekEntry: peekKey.length > 0
    property var pressEntry: null
    property var categoryDrag: null
    property var target: null
    property var pendingOrder: null
    property point pointer: Qt.point(0,0)
    property point origin: Qt.point(0,0)
    property real heldWidth: 0
    property real dragOffsetX: 0
    property real dragOffsetY: 0
    property string tugKey: ""
    property real tugAmount: 0
    readonly property bool categoryDragging: categoryDrag !== null
    readonly property int scrollDirection: {
        if (!categoryDragging) return 0
        const at=rail.mapToItem(categories,pointer.x,pointer.y)
        if (at.x<0 || at.x>=categories.width) return 0
        // Keep edge scrolling in the adjacent chrome, outside valid row slots.
        // Hovering the first or last row then keeps its insertion point stable.
        return at.y<0 && at.y>=-16 ? -1 : at.y>=categories.height && at.y<categories.height+16 ? 1 : 0
    }
    readonly property bool focusWithin: activeFocus
    readonly property real rowHeight: Math.max(32, Theme.captionSize + 18)
    readonly property real faceHeight: rowHeight - 8
    readonly property real rowGap: Math.round(4+2*(Theme.scale-1))
    readonly property real faceInset: (rowHeight-faceHeight)/2
    readonly property real corner: 4
    readonly property real cutWidth: 5
    readonly property real cutHeight: 6
    readonly property real ordinaryWidth: Math.min(width, insideWidth + Math.ceil(12 * Theme.scale))
    readonly property color paperBase: Qt.tint(Theme.content,Qt.rgba(Theme.text.r,Theme.text.g,Theme.text.b,Theme.dark ? 0.025 : 0.012))
    signal dismissRequested()
    signal contextRequested(string key)
    signal categoriesRequested()
    signal orderMenuRequested(var category, Item anchor, point position)
    signal reorderRequested(var category, int direction)
    signal dropBrowseRequested()
    signal taskMoved(string destination)
    signal detachRequested(string id, real version, string context, string profile)
    signal dropError(string message)
    signal regionChanged()

    function scheduleRegion() { Qt.callLater(rail.regionChanged) }
    onXChanged: scheduleRegion()
    onYChanged: scheduleRegion()
    onWidthChanged: scheduleRegion()
    onHeightChanged: scheduleRegion()
    onVisibleChanged: {
        scheduleRegion()
        if (!visible) { finishCategoryDrag(false); cancelPeek() }
    }
    onBlockedChanged: if (blocked) { finishCategoryDrag(false); cancelPeek() }
    onMenuOpenChanged: if (!menuOpen) closeDelay.restart()
    onDraggingTaskChanged: if (draggingTask) cancelPeek()
    function faceEdge(y) {
        if (y<corner) {
            const t=1-Math.sqrt(Math.max(0,y)/corner)
            return corner*t*t
        }
        return cutWidth*Math.max(0,y-faceHeight+cutHeight)/cutHeight
    }
    function paperTint(ink: color, amount: real): color {
        return Qt.tint(paperBase,Qt.rgba(ink.r,ink.g,ink.b,amount))
    }
    function faces(panelLeft) {
        const rects=[]
        if (!visible || outsideWidth<=0 || !categories.contentItem) return rects
        const viewport=categories.mapToItem(null,0,0)
        for (const child of categories.contentItem.children) {
            const slot=child as BookmarkSlot
            if (!slot || !slot.visible) continue
            const item=slot.bookmark
            const at=item.mapToItem(null,0,0)
            if (panelLeft<=at.x) continue
            const faceTop=at.y+faceInset
            const top=Math.max(Math.floor(viewport.y),Math.floor(faceTop))
            const bottom=Math.min(Math.ceil(viewport.y+categories.height),Math.ceil(faceTop+faceHeight))
            let start=top
            let previousLeft=panelLeft
            for (let y=top; y<bottom; ++y) {
                const nearMiddle=Math.max(y,Math.min(y+1,faceTop+faceHeight/2))
                const left=Math.floor(at.x+faceEdge(nearMiddle-faceTop))
                if (left===previousLeft) continue
                if (start<y && previousLeft<panelLeft)
                    rects.push(Qt.rect(previousLeft,start,panelLeft-previousLeft,y-start))
                start=y
                previousLeft=left
            }
            if (start<bottom && previousLeft<panelLeft)
                rects.push(Qt.rect(previousLeft,start,panelLeft-previousLeft,bottom-start))
        }
        return rects
    }
    function entryAt(point, sorting) {
        const at=rail.mapToItem(categories,point.x,point.y)
        if (at.y<0 || at.y>=categories.height || at.x<0 || at.x>=categories.width) return null
        const row=categories.indexAt(at.x,at.y+categories.contentY)
        // ListView indexes the slot, while the visible face is right aligned inside it.
        const slot=categories.itemAtIndex(row) as BookmarkSlot
        if (!slot) return null
        const item=slot.bookmark
        const local=rail.mapToItem(item,point.x,point.y)
        const faceY=local.y-faceInset
        if (!sorting && (local.x<0 || local.x>=item.width || (point.x<outsideWidth &&
            (faceY<0 || faceY>=faceHeight || local.x<faceEdge(faceY))))) return null
        return { item:item, after:local.y>item.height/2 }
    }
    function cancelPeek() {
        openDelay.stop()
        closeDelay.stop()
        peekKey=""
    }
    function requestPeek(key, immediate) {
        if (blocked || expanded || pressEntry || categoryDragging || draggingTask) return
        closeDelay.stop()
        if (immediate) { openDelay.stop(); peekKey=key }
        else if (openDelay.key!==key || !openDelay.running) { openDelay.key=key; openDelay.restart() }
    }
    function chooseContext(key) {
        contextRequested(key)
        if (!pinned) { cancelPeek(); dismissRequested() }
        if (!reduceMotion && !pinned && key!=="today") {
            tugKey=key
            tugAmount=3
            tugAnimation.restart()
        }
    }
    function focusCategories() { allCategories.forceActiveFocus(Qt.TabFocusReason) }
    function revealCategory(key) {
        const index=workspace.widgetCategoryRows.indexOf(key)
        if (index<0) return false
        categories.forceLayout()
        categories.currentIndex=index
        categories.positionViewAtIndex(index,ListView.Contain)
        return true
    }
    function focusCategory(key) {
        if (!revealCategory(key)) { focusCategories(); return }
        categories.forceActiveFocus(Qt.TabFocusReason)
        Qt.callLater(function() {
            const slot=categories.currentItem as BookmarkSlot
            if (categories.activeFocus && slot) slot.bookmark.forceActiveFocus(Qt.TabFocusReason)
        })
    }
    function focusStep(step) {
        const count=categories.count
        const index=workspace.widgetCategoryRows.indexOf(focusedKey)
        const current=today.activeFocus ? -1 : allCategories.activeFocus ? count : index
        const next=(current+1+step+count+2)%(count+2)-1
        if(next<0)today.forceActiveFocus(Qt.TabFocusReason)
        else if(next===count)focusCategories()
        else focusCategory(workspace.widgetCategoryRows.entry(next).key)
    }
    function valid(entry) {
        const row=workspace.widgetCategoryRows.entry(workspace.widgetCategoryRows.indexOf(entry.key))
        return row.key===entry.key && row.rowVersion===entry.rowVersion
    }
    function syncTarget() {
        const hit=entryAt(pointer,true)
        const candidate=hit ? hit.item.category : null
        target=candidate && candidate.key!==categoryDrag.key &&
               candidate.kind===categoryDrag.kind && candidate.parentId===categoryDrag.parentId ?
                   {entry:candidate, after:hit.after} : null
    }
    function submitOrder(order) {
        if (order.profile!==workspace.widgetProfileToken || !valid(order.source) || !valid(order.target)) {
            dropError(qsTr("分类已变化，请重新拖动。"))
            return
        }
        if (!workspace.dropWidgetCategory(order.source.key,order.source.rowVersion,order.target.key,
                                          order.target.rowVersion,order.after,order.profile))
            dropError(workspace.errorText || qsTr("无法调整分类顺序，请重试。"))
    }
    function finishCategoryDrag(commit) {
        const source=categoryDrag
        const destination=target
        pressEntry=null
        categoryDrag=null
        target=null
        heldWidth=0
        if (source) holdPeekAfterReorder=true
        if(source || blocked || !visible) hoverKey=""
        cancelPeek()
        if (!commit || !source || !destination) return
        const order={source:source,target:destination.entry,after:destination.after,profile:source.profile}
        if (workspace.backgroundBusy && !pendingOrder) { pendingOrder=order; orderDeadline.restart() }
        else if (!workspace.busy) submitOrder(order)
        else dropError(qsTr("正在处理，请稍后重新拖动。"))
    }
    Timer { id: openDelay; property string key: ""; interval:100; onTriggered: if (!rail.pressEntry) rail.peekKey=key }
    Timer { id: closeDelay; interval:220; onTriggered: if (!rail.pressEntry && !rail.menuOpen && !rail.draggingTask) rail.peekKey="" }
    NumberAnimation {id:tugAnimation;target:rail;property:"tugAmount";to:0;duration:150;easing.type:Easing.OutCubic}
    onReduceMotionChanged: if (reduceMotion) { tugAnimation.stop(); tugAmount=0 }
    Timer {
        id: orderDeadline; interval:2000
        onTriggered: {
            rail.pendingOrder=null
            rail.dropError(qsTr("分类顺序尚未保存，请重新拖动。"))
        }
    }
    onScrollDirectionChanged: {
        scrollTick.stop()
        scrollDwell.stop()
        if (scrollDirection) scrollDwell.start()
    }
    Timer { id:scrollDwell; interval:250; onTriggered:scrollTick.start() }
    Timer {
        id:scrollTick; interval:30; repeat:true
        onTriggered: {
            const min=categories.originY
            const max=Math.max(min,min+categories.contentHeight-categories.height)
            const previous=categories.contentY
            categories.contentY=Math.min(max,Math.max(min,previous+8*rail.scrollDirection))
            if (categories.contentY===previous) stop()
        }
    }
    Connections {
        target:rail.workspace
        function onWidgetCategoriesChanged() {
            if (rail.pressEntry && !rail.valid(rail.pressEntry)) rail.finishCategoryDrag(false)
            else if (rail.categoryDrag && rail.target && !rail.valid(rail.target.entry)) rail.finishCategoryDrag(false)
            rail.scheduleRegion()
        }
        function onWidgetBrowseChanged() {
            if (rail.pressEntry && rail.pressEntry.profile!==rail.workspace.widgetProfileToken)
                rail.finishCategoryDrag(false)
        }
        function onStateChanged() {
            if (!rail.pendingOrder || rail.workspace.busy) return
            const order=rail.pendingOrder
            rail.pendingOrder=null
            orderDeadline.stop()
            Qt.callLater(function(){ rail.submitOrder(order) })
        }
    }
    Keys.onEscapePressed: {
        if (rail.categoryDragging || rail.pressEntry) rail.finishCategoryDrag(false)
        else { rail.cancelPeek(); rail.dismissRequested() }
    }

    component BookmarkFace: Shape {
        id: face
        required property color paperTop
        required property color paperBottom
        property color outline: "transparent"
        property real outlineWidth: -1
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            fillColor: face.paperTop
            fillGradient: LinearGradient {
                x1:0; y1:0; x2:0; y2:face.height
                GradientStop {position:0; color:face.paperTop}
                GradientStop {position:1; color:face.paperBottom}
            }
            strokeColor: face.outline
            strokeWidth: face.outlineWidth
            joinStyle: ShapePath.RoundJoin
            startX: 0.75+rail.corner; startY: 0.75
            PathLine { x: face.width-0.75; y: 0.75 }
            PathLine { x: face.width-0.75; y: face.height-0.75 }
            PathLine { x: 0.75+rail.cutWidth; y: face.height-0.75 }
            PathLine { x: 0.75; y: face.height-0.75-rail.cutHeight }
            PathLine { x: 0.75; y: 0.75+rail.corner }
            PathQuad { controlX: 0.75; controlY: 0.75; x: 0.75+rail.corner; y: 0.75 }
        }
    }

    Rectangle {
        anchors.top:parent.top; anchors.bottom:parent.bottom; anchors.right:parent.right
        width:rail.insideWidth
        gradient:Gradient {
            orientation:Gradient.Horizontal
            GradientStop {position:0;color:Qt.rgba(Theme.text.r,Theme.text.g,Theme.text.b,Theme.dark ? 0.032 : 0.022)}
            GradientStop {position:1;color:Qt.rgba(Theme.text.r,Theme.text.g,Theme.text.b,0)}
        }
    }
    ToolButton {
        id: today; objectName:"widgetBrowseToday"
        anchors.right:parent.right; width:rail.insideWidth; height:rail.rowHeight
        text:rail.expanded ? qsTr("今天") : ""
        Accessible.name:qsTr("今天")
        checked:rail.workspace.widgetContext==="today"; enabled:!rail.blocked
        background:Rectangle {
            y:rail.faceInset; height:rail.faceHeight; radius:4
            color:today.down ? Theme.pressed : Qt.tint(Theme.content,
                Qt.rgba(Theme.accent.r,Theme.accent.g,Theme.accent.b,today.checked ? 0.08 : today.hovered ? 0.05 : 0.02))
            border.width:today.visualFocus ? 1 : 0
            border.color:Theme.accent
        }
        contentItem: Row {
            spacing:4
            AppIcon {name:"today"; width:14*Theme.scale; height:parent.height; ink:today.checked?Theme.accent:Theme.secondary}
            Label {text:today.text; color:Theme.text; font.pixelSize:Theme.captionSize; anchors.verticalCenter:parent.verticalCenter}
        }
        onClicked:rail.chooseContext("today")
        Keys.onDownPressed:rail.focusStep(1)
        Keys.onUpPressed:rail.focusStep(-1)
    }
    ListView {
        id: categories; objectName:"widgetCategoryRailList"
        anchors.top:today.bottom; anchors.bottom:allCategories.top
        anchors.topMargin:2; anchors.bottomMargin:2
        anchors.left:parent.left; anchors.right:parent.right
        clip:true; spacing:rail.rowGap
        model:rail.workspace.widgetCategoryRows
        DS.ScrollPhysics {target:categories; keyboardNavigationEnabled:false}
        onContentYChanged: {
            if (rail.categoryDragging) rail.syncTarget()
            else rail.cancelPeek()
            rail.scheduleRegion()
        }
        delegate: BookmarkSlot {}
        move: Transition {enabled:!rail.reduceMotion;NumberAnimation {properties:"y";duration:150;easing.type:Easing.OutCubic}}
        moveDisplaced: Transition {enabled:!rail.reduceMotion;NumberAnimation {properties:"y";duration:150;easing.type:Easing.OutCubic}}
    }
    component BookmarkSlot: Item {
            id: slot
            required property var categoryRow
            property alias bookmark: entry
            width:categories.width; height:rail.rowHeight
            onYChanged:rail.scheduleRegion()
            ToolButton {
                id: entry
                readonly property var category:slot.categoryRow
                readonly property bool showName:rail.expanded || rail.peekKey===category.key
                readonly property bool sourceOfReorder: !!rail.categoryDrag && rail.categoryDrag.key===category.key
                readonly property bool isPressed: down || (!!rail.pressEntry && rail.pressEntry.key===category.key)
                readonly property bool pointerOver: rail.hoverKey===category.key && !rail.menuOpen && !rail.categoryDragging && !rail.draggingTask
                readonly property bool keyboardOutline: visualFocus && enabled && !rail.categoryDragging && !rail.draggingTask && !rail.menuOpen
                readonly property string faceState: !enabled ? "unavailable" : sourceOfReorder ? "reorderSource" :
                    taskTarget.feedbackActive ? (taskTarget.allowed ? "receive" : "reject") :
                    isPressed ? "pressed" : pointerOver ? "hover" : checked ? "current" : "rest"
                readonly property real compactWidth:Math.max(rail.ordinaryWidth,shortMeasure.advanceWidth+leftPadding+rightPadding)
                readonly property real desiredWidth:rail.expanded ? rail.insideWidth : Math.min(slot.width,
                    (showName ? Math.max(compactWidth,measure.advanceWidth+leftPadding+rightPadding+4*Theme.scale) : compactWidth) +
                    (rail.tugKey===category.key ? rail.tugAmount : 0))
                objectName:"widgetShortcut-"+category.key
                anchors.right:parent.right
                width:rail.pressEntry && rail.pressEntry.key===category.key ? rail.heldWidth : desiredWidth
                height:parent.height
                padding:0
                leftPadding:12*Theme.scale+category.depth*2*Theme.scale
                rightPadding:7*Theme.scale
                text:category.title
                checked:rail.workspace.widgetContext===category.key
                Accessible.name:category.path
                Accessible.selected:checked
                enabled:!rail.blocked
                Behavior on width {
                    enabled:!rail.reduceMotion && !rail.pressEntry && rail.tugAmount===0
                    NumberAnimation {duration:180; easing.type:Easing.OutCubic}
                }
                onWidthChanged:rail.scheduleRegion()
                onXChanged:rail.scheduleRegion()
                onYChanged:rail.scheduleRegion()
                Component.onCompleted:rail.scheduleRegion()
                Component.onDestruction:rail.scheduleRegion()
                TextMetrics {id:measure; text:entry.text; font.family:Theme.fontFamily; font.pixelSize:Theme.captionSize; font.weight:Font.Medium}
                TextMetrics {id:shortMeasure; text:entry.category.shortLabel; font.family:Theme.fontFamily; font.pixelSize:Theme.captionSize; font.weight:Font.Medium}
                background: BookmarkFace {
                    id: entryFace
                    y:rail.faceInset; height:rail.faceHeight
                    readonly property color mark: Theme.catalogColor(entry.category.colorKey)
                    readonly property bool dimmed: entry.faceState==="unavailable" || entry.faceState==="reorderSource"
                    readonly property real feedbackTint: {
                        switch (entry.faceState) {
                        case "pressed": return 0.08
                        case "receive": return 0.045
                        case "hover": return entry.checked ? 0.02 : 0.028
                        default: return 0
                        }
                    }
                    readonly property real tintTop: (Theme.dark ? 0.05 : 0.035)+(entry.checked ? 0.055 : 0)+feedbackTint
                    paperTop: dimmed ? rail.paperTint(Theme.secondary,0.04) :
                        Theme.highContrast ? (entry.faceState==="pressed" ? Theme.pressed : entry.checked ? Theme.selected : Theme.content) : rail.paperTint(mark,tintTop)
                    paperBottom: dimmed || Theme.highContrast ? paperTop : rail.paperTint(mark,tintTop+0.025)
                    outline: entry.keyboardOutline ? Theme.accent : Theme.highContrast ? Theme.secondary : "transparent"
                    outlineWidth: entry.keyboardOutline ? 1.3 : Theme.highContrast ? 1 : -1
                    Rectangle {
                        x:5*Theme.scale; anchors.verticalCenter:parent.verticalCenter
                        height:Math.min(10*Theme.scale,parent.height-6); width:entry.checked ? 2.5 : 1.5; radius:1
                        color:rail.paperTint(entryFace.mark,entryFace.dimmed ? 0.43 : entry.checked || Theme.highContrast ? 1 : 0.74)
                        visible:entry.checked || entry.category.depth>0 || entry.category.colorKey!=="neutral"
                    }
                    Row {
                        anchors.right:parent.right; anchors.rightMargin:5
                        anchors.bottom:parent.bottom; anchors.bottomMargin:2.5
                        spacing:2
                        visible:entry.faceState==="receive" || entry.faceState==="reject"
                        Rectangle {
                            width:entry.faceState==="receive" ? 10 : 4
                            height:1.5; radius:1
                            color:entry.faceState==="receive" ? Theme.accent : Theme.danger
                        }
                        Rectangle {visible:entry.faceState==="reject";width:4;height:1.5;radius:1;color:Theme.danger}
                    }
                }
                contentItem: CategoryNameLabel {
                    objectName:"widgetCategoryName"
                    text:entry.showName ? entry.text : entry.category.shortLabel
                    fullPath:entry.category.path
                    hintEnabled:entry.showName
                    hintHovered:rail.hoverKey===entry.category.key
                    hintFocused:entry.visualFocus
                    hintForPath:entry.category.depth>0
                    hintBlocked:rail.suppressHints || rail.categoryDragging || categories.moving
                    font.family:Theme.fontFamily
                    font.pixelSize:Theme.captionSize
                    font.weight:entry.checked?Font.Medium:Font.Normal
                    color:entryFace.dimmed && !Theme.highContrast ? Theme.secondary : Theme.text
                }
                onActiveFocusChanged: if (activeFocus) { rail.focusedKey=category.key;rail.requestPeek(category.key,true) }
                onClicked:rail.chooseContext(category.key)
                Keys.onReturnPressed:rail.chooseContext(category.key)
                Keys.onPressed:function(event) {
                    if (event.key===Qt.Key_Menu || (event.key===Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) {
                        rail.orderMenuRequested(category,entry,Qt.point(width,height))
                        event.accepted=true
                    }
                }
                Keys.onUpPressed:function(event){if(event.modifiers & Qt.AltModifier)rail.reorderRequested(category,-1);else rail.focusStep(-1)}
                Keys.onDownPressed:function(event){if(event.modifiers & Qt.AltModifier)rail.reorderRequested(category,1);else rail.focusStep(1)}
                Rectangle {
                    x:Math.max(6,rail.outsideWidth-entry.x)
                    width:Math.max(0,parent.width-x-3); height:1.5; radius:0.75
                    y:rail.target && rail.target.after ? parent.height-1.5 : 0
                    color:Theme.accent
                    visible:!!rail.target && rail.target.entry.key===entry.category.key
                }
                WidgetCategoryDropTarget {
                    id:taskTarget
                    workspace:rail.workspace;contextKey:entry.category.key;destinationName:entry.category.path
                    blocked:rail.blocked
                    showStandardHighlight:false
                    onDetachRequested:function(id,version,context,profile){rail.detachRequested(id,version,context,profile)}
                    onMoveAccepted:function(destination){rail.taskMoved(destination)}
                    onErrorReported:function(message){rail.dropError(message)}
                }
            }
    }
    QtObject {
        id: routeMask
        function contains(at: point): bool {
            return !!rail.entryAt(Qt.point(at.x+pointerRoute.x,at.y+pointerRoute.y),false)
        }
    }
    MouseArea {
        id: pointerRoute
        objectName:"widgetCategoryPointerRoute"
        anchors.fill:categories
        z:2
        containmentMask:routeMask
        hoverEnabled:true; preventStealing:true
        acceptedButtons:Qt.LeftButton | Qt.RightButton
        cursorShape:rail.categoryDragging ? Qt.ClosedHandCursor : Qt.ArrowCursor
        enabled:!rail.blocked && !rail.draggingTask
        onPressed:function(mouse) {
            const at=mapToItem(rail,mouse.x,mouse.y)
            const hit=rail.entryAt(at,false)
            if (!hit) { mouse.accepted=false; return }
            if (mouse.button===Qt.RightButton || (Qt.platform.os==="osx" && (mouse.modifiers & Qt.MetaModifier))) {
                rail.orderMenuRequested(hit.item.category,hit.item,mapToItem(hit.item,mouse.x,mouse.y))
                return
            }
            openDelay.stop(); closeDelay.stop()
            rail.heldWidth=hit.item.width
            const local=mapToItem(hit.item,mouse.x,mouse.y)
            rail.dragOffsetX=local.x
            rail.dragOffsetY=local.y
            rail.origin=at
            rail.pressEntry=Object.assign({profile:rail.workspace.widgetProfileToken},hit.item.category)
        }
        onPositionChanged:function(mouse) {
            const next=mapToItem(rail,mouse.x,mouse.y)
            if (rail.holdPeekAfterReorder && !rail.pressEntry &&
                Math.abs(next.x-rail.pointer.x)+Math.abs(next.y-rail.pointer.y)<1) return
            rail.holdPeekAfterReorder=false
            rail.pointer=next
            if (!rail.pressEntry) {
                const hit=rail.entryAt(rail.pointer,false)
                rail.hoverKey=hit ? hit.item.category.key : ""
                if (hit) rail.requestPeek(hit.item.category.key,false)
                else { openDelay.stop(); closeDelay.restart() }
                return
            }
            if (!rail.categoryDragging && Math.abs(rail.pointer.x-rail.origin.x)+Math.abs(rail.pointer.y-rail.origin.y)>=rail.workspace.dragDistance)
                rail.categoryDrag=rail.pressEntry
            if (rail.categoryDragging) rail.syncTarget()
        }
        onExited: {
            rail.hoverKey=""
            openDelay.stop()
            if (!rail.pressEntry) closeDelay.restart()
        }
        onReleased:function(mouse) {
            const entry=rail.pressEntry
            const wasDragging=rail.categoryDragging
            if (wasDragging) {
                rail.pointer=mapToItem(rail,mouse.x,mouse.y)
                rail.syncTarget()
            }
            rail.finishCategoryDrag(true)
            if (entry && !wasDragging && rail.valid(entry)) rail.chooseContext(entry.key)
        }
        onCanceled:rail.finishCategoryDrag(false)
    }
    BookmarkFace {
        visible:rail.categoryDragging
        z:3
        width:rail.heldWidth
        height:rail.faceHeight
        readonly property color mark:Theme.catalogColor(rail.categoryDrag ? rail.categoryDrag.colorKey : "neutral")
        paperTop:Theme.highContrast ? Theme.content : rail.paperTint(mark,0.10)
        paperBottom:Theme.highContrast ? paperTop : rail.paperTint(mark,0.135)
        outline:Theme.secondary; outlineWidth:Theme.highContrast ? 1 : -1
        x:Math.max(rail.outsideWidth,Math.min(rail.width-width,rail.pointer.x-rail.dragOffsetX))
        y:Math.max(0,Math.min(rail.height-height,rail.pointer.y-rail.dragOffsetY))
        Label {
            anchors.fill:parent; anchors.leftMargin:6;anchors.rightMargin:4
            verticalAlignment:Text.AlignVCenter;elide:Text.ElideRight
            text:rail.categoryDrag ? rail.categoryDrag.title : ""
            font.pixelSize:Theme.captionSize;color:Theme.text
        }
    }
    ToolButton {
        id:allCategories; objectName:"widgetRailCategories"
        anchors.right:parent.right; anchors.bottom:parent.bottom
        width:rail.insideWidth; height:rail.rowHeight
        Accessible.name:qsTr("查找分类")
        enabled:!rail.blocked
        contentItem:AppIcon {name:"search";ink:Theme.secondary}
        onClicked:rail.categoriesRequested()
        Keys.onDownPressed:rail.focusStep(1)
        Keys.onUpPressed:rail.focusStep(-1)
        WidgetCategoryDropTarget {
            workspace:rail.workspace; browseOnly:true; blocked:rail.blocked
            onBrowseRequested:rail.dropBrowseRequested()
        }
    }
}
