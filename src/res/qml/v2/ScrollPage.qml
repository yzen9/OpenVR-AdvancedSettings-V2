import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings

// Scrollable body for V2 pages. Children go into a ColumnLayout that spans
// the page width minus the page margins.
Flickable {
    id: page
    default property alias content: column.data
    property real spacing: Theme.spacing + 4

    clip: true
    contentWidth: width
    contentHeight: column.implicitHeight + Theme.pageMargin * 1.5
    boundsBehavior: Flickable.StopAtBounds
    flickableDirection: Flickable.VerticalFlick
    interactive: contentHeight > height

    ColumnLayout {
        id: column
        x: Theme.pageMargin
        y: 4
        width: page.width - Theme.pageMargin * 2
        spacing: page.spacing
    }

    ScrollBar.vertical: ScrollBar {
        id: verticalBar
        policy: page.interactive ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
        width: 14
        contentItem: Rectangle {
            implicitWidth: 6
            radius: 3
            color: verticalBar.pressed ? Theme.textMuted : Theme.withAlpha(Theme.textMuted, 0.45)
        }
    }
}
