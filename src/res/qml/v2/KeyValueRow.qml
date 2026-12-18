import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// Compact technical line: label on the left, value on the right.
Item {
    id: kv
    property string label: ""
    property string value: ""
    property string detail: ""
    property color valueColor: Theme.textStrong
    property bool divider: true
    default property alias trailing: extra.data

    Layout.fillWidth: true
    implicitHeight: Math.max(Math.round(Theme.controlHeight * 0.95), line.implicitHeight + 12)

    Rectangle {
        visible: kv.divider
        width: parent.width
        height: 1
        color: Theme.divider
    }

    RowLayout {
        id: line
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        spacing: 12
        Text {
            Layout.fillWidth: true
            text: kv.label
            color: Theme.textSecondary
            font.pointSize: Theme.fontBody - 1
            elide: Text.ElideRight
        }
        Text {
            visible: kv.detail.length > 0
            text: kv.detail
            color: Theme.textMuted
            font.pointSize: Theme.fontCaption
        }
        RowLayout {
            id: extra
            spacing: 8
        }
        Text {
            visible: kv.value.length > 0
            Layout.maximumWidth: Math.round(line.width * 0.68)
            elide: Text.ElideMiddle
            text: kv.value
            color: kv.valueColor
            font.pointSize: Theme.fontBody - 1
            font.weight: Font.Medium
            font.features: { "tnum": 1 }
        }
    }
}
