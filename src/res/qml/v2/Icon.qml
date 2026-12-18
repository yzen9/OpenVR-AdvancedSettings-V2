import QtQuick
import QtQuick.Shapes
import ovras.advsettings
import "icons.js" as Icons

// Theme aware vector icon. Drawn with Shapes (curve renderer) so it stays
// antialiased in the overlay render target, which has no MSAA.
Item {
    id: icon
    property string name: ""
    property color color: Theme.icon
    property real size: 24
    property real strokeWidth: 2

    implicitWidth: size
    implicitHeight: size

    Shape {
        width: 24
        height: 24
        anchors.centerIn: parent
        scale: icon.size / 24
        preferredRendererType: Shape.CurveRenderer
        visible: icon.name.length > 0
        ShapePath {
            strokeColor: icon.color
            strokeWidth: icon.strokeWidth
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg {
                path: Icons.path(icon.name)
            }
        }
    }
}
