import QtQuick
import QtQuick.Shapes
import ovras.advsettings
import "icons.js" as Icons

// Theme aware vector icon from the bundled sets (Flaticon UIcons for the
// interface, Simple Icons for brand logos, see THIRD_PARTY_NOTICES.md).
// Drawn with Shapes (curve renderer) so it stays antialiased in the overlay
// render target, which has no MSAA.
Item {
    id: icon
    property string name: ""
    property color color: Theme.icon
    property real size: 20
    // Brand logos are monochrome by default; set to show the official color.
    property bool brandColor: false

    readonly property bool available: Icons.path(name).length > 0

    implicitWidth: size
    implicitHeight: size
    visible: available

    Shape {
        width: 24
        height: 24
        anchors.centerIn: parent
        scale: icon.size / 24
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeWidth: -1
            strokeColor: "transparent"
            fillColor: icon.brandColor && Icons.isBrand(icon.name)
                       ? Icons.brandColor(icon.name) : icon.color
            fillRule: ShapePath.WindingFill
            PathSvg {
                path: Icons.path(icon.name)
            }
        }
    }
}
