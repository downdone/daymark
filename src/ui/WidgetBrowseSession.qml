pragma ComponentBehavior: Bound
import QtQuick

QtObject {
    id: root
    required property TaskWorkspace workspace
    required property ListView list
    required property var titleInput
    required property var preview
    signal resetDraftContext()
    signal resumeDraft()
    signal resetPicker()

    property var browseDrafts:({})
    property var browsePositions:({})
    property string browseProfile:""
    property string shownBrowseKey:""
    function stashBrowsePosition() {
        if(!shownBrowseKey || browseProfile!==workspace.widgetProfileToken)return
        const row=list.indexAt(1,list.contentY+1)
        const item=list.itemAtIndex(row) as WidgetTaskRow
        const current=list.currentItem as WidgetTaskRow
        browsePositions[shownBrowseKey]={anchor:item?item.taskId:"",offset:item?list.contentY-item.y:0,current:current?current.taskId:""}
    }
    function restoreBrowsePosition() {
        list.forceLayout()
        const state=browsePositions[workspace.widgetBrowseKey]
        if(!state){list.positionViewAtBeginning();list.currentIndex=list.count?0:-1;return}
        const anchor=workspace.widgetTaskIndex(state.anchor)
        if(anchor>=0){list.positionViewAtIndex(anchor,ListView.Beginning);list.contentY=Math.max(list.originY,Math.min(list.originY+Math.max(0,list.contentHeight-list.height),list.contentY+state.offset))}
        else list.positionViewAtBeginning()
        const current=workspace.widgetTaskIndex(state.current);list.currentIndex=current>=0?current:list.count?Math.max(0,anchor):-1
    }
    function syncBrowsePresentation() {
        const profile=workspace.widgetProfileToken
        const key=workspace.widgetBrowseKey
        if(browseProfile!==profile || shownBrowseKey!==key){
            const previous=JSON.stringify([browseProfile,shownBrowseKey])
            if(shownBrowseKey && titleInput.text.length){
                browseDrafts[previous]={text:titleInput.text,ignored:preview.ignored,overrides:preview.overrides}
            }else delete browseDrafts[previous]
            const next=browseDrafts[JSON.stringify([profile,key])]
            titleInput.clear()
            root.resetDraftContext()
            if(next){
                titleInput.text=next.text
                preview.ignored=next.ignored
                preview.overrides=next.overrides
                root.resumeDraft()
            }
        }
        if(browseProfile!==workspace.widgetProfileToken){browsePositions=({});browseProfile=workspace.widgetProfileToken;shownBrowseKey="";root.resetPicker()}
        if(shownBrowseKey!==workspace.widgetBrowseKey){shownBrowseKey=workspace.widgetBrowseKey;Qt.callLater(restoreBrowsePosition)}
    }
}
