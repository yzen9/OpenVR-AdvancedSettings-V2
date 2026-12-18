import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings

// Expandable group for advanced settings: collapsed by default so the
// common options stay readable in the headset.
ColumnLayout {
    id: disclosure
    property string title: qsTr("Advanced")
    property string summary: ""
    property bool expanded: false
    default property alias content: body.data

    Layout.fillWidth: true
    spacing: 0

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: 1
        color: Theme.divider
    }

    Button {
        id: headerButton
        Layout.fillWidth: true
        implicitHeight: Theme.controlHeight + 4
        hoverEnabled: true
        leftPadding: 0
        rightPadding: 0
        background: Rectangle {
            color: "transparent"
            border.width: headerButton.visualFocus ? 2 : 0
            border.color: Theme.accent
            radius: Theme.radiusSmall
        }
        contentItem: RowLayout {
            spacing: 8
            Icon {
                name: disclosure.expanded ? "chevronDown" : "chevronRight"
                size: 16
                color: Theme.textSecondary
            }
            Text {
                text: disclosure.title
                color: headerButton.hovered ? Theme.textStrong : Theme.text
                font.pointSize: Theme.fontBody - 1
                font.weight: Font.Medium
            }
            Text {
                Layout.fillWidth: true
                visible: !disclosure.expanded && disclosure.summary.length > 0
                text: disclosure.summary
                color: Theme.textMuted
                font.pointSize: Theme.fontCaption
                elide: Text.ElideRight
            }
        }
        onClicked: {
            OverlayController.playActivationSound()
            disclosure.expanded = !disclosure.expanded
        }
    }

    ColumnLayout {
        id: body
        visible: disclosure.expanded
        Layout.fillWidth: true
        Layout.leftMargin: 24
        spacing: 0
    }
}
