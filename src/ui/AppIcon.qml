import QtQuick
import DaymarkStyle as DS

DS.Glyph {
    id: icon
    objectName: "daymarkIcon"
    // Scaled software layers crop paths in the transparent desktop widget.
    // Keep native MSAA and the main window's nested scroll clipping intact.
    layer.enabled: GraphicsInfo.api !== GraphicsInfo.Software || Screen.devicePixelRatio === 1
                   || !icon.Window.window || icon.Window.window.objectName !== "widgetWindow"
}
