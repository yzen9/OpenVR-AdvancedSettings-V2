import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// One setting: label, short description and its control on the right.
// "details" adds an info button that reveals a longer explanation on demand.
Item {
    id: row
    property string label: ""
    property string description: ""
    property string details: ""
    property string iconName: ""
    property color iconColor: Theme.textSecondary
    property bool divider: true
    property bool dimmed: false
    default property alias control: controlHolder.data
    property bool detailsOpen: false

    Layout.fillWidth: true
    implicitHeight: Math.max(Theme.rowHeight, layout.implicitHeight + 16)
    opacity: dimmed ? 0.5 : 1.0

    Rectangle {
        visible: row.divider
        anchors.top: parent.top
        width: parent.width
        height: 1
        color: Theme.divider
    }

    ColumnLayout {
        id: layout
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Icon {
                visible: row.iconName.length > 0
                name: row.iconName
                size: 18
                color: row.iconColor
            }

            ColumnLayout {
                Layout.fillWidth: true
                // Leaves the control its full width, long labels elide instead.
                Layout.maximumWidth: Math.max(80, layout.width - controlHolder.implicitWidth
                                              - (row.iconName.length > 0 ? 32 : 0) - 14)
                spacing: 2
                // Plain item: the label keeps its natural width and only
                // elides when the row is really too narrow.
                Item {
                    Layout.fillWidth: true
                    implicitHeight: labelText.implicitHeight
                    Text {
                        id: labelText
                        width: Math.min(implicitWidth, parent.width - (info.visible ? info.width + 6 : 0))
                        text: row.label
                        color: row.enabled ? Theme.text : Theme.textDisabled
                        font.pointSize: Theme.fontBody
                        elide: Text.ElideRight
                    }
                    InfoButton {
                        id: info
                        x: labelText.width + 6
                        anchors.verticalCenter: labelText.verticalCenter
                        visible: row.details.length > 0
                        open: row.detailsOpen
                        onClicked: row.detailsOpen = !row.detailsOpen
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: row.description
                    visible: text.length > 0
                    color: Theme.textMuted
                    font.pointSize: Theme.fontCaption
                    wrapMode: Text.WordWrap
                }
            }

            RowLayout {
                id: controlHolder
                spacing: 10
                Layout.alignment: Qt.AlignVCenter | Qt.AlignRight
            }
        }

        Rectangle {
            visible: row.detailsOpen
            Layout.fillWidth: true
            Layout.leftMargin: row.iconName.length > 0 ? 32 : 0
            implicitHeight: detailsText.implicitHeight + 20
            radius: Theme.radiusSmall
            color: Theme.withAlpha(Theme.accent, 0.08)
            Text {
                id: detailsText
                anchors.fill: parent
                anchors.margins: 10
                text: row.details
                color: Theme.textSecondary
                font.pointSize: Theme.fontCaption
                wrapMode: Text.WordWrap
            }
        }
    }
}
