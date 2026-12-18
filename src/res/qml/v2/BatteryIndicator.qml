import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// Battery level with percentage. level: 0..1
RowLayout {
    id: battery
    property real level: 0
    property bool charging: false
    readonly property color tone: charging ? Theme.accent
                                : level < 0.15 ? Theme.danger
                                : level < 0.35 ? Theme.warning : Theme.success
    spacing: 8

    Item {
        Layout.preferredWidth: 30
        Layout.preferredHeight: 16
        Rectangle {
            id: body
            width: 27
            height: 16
            radius: 4
            color: "transparent"
            border.width: 2
            border.color: Theme.textMuted
            Rectangle {
                x: 3
                y: 3
                height: parent.height - 6
                width: Math.max(2, (parent.width - 6) * Math.max(0, Math.min(1, battery.level)))
                radius: 1.5
                color: battery.tone
            }
        }
        Rectangle {
            anchors.left: body.right
            anchors.leftMargin: 1
            anchors.verticalCenter: body.verticalCenter
            width: 2.5
            height: 6
            radius: 1
            color: Theme.textMuted
        }
    }
    Text {
        text: Math.round(battery.level * 100) + "%"
        color: battery.level < 0.15 && !battery.charging ? Theme.danger : Theme.textSecondary
        font.pointSize: Theme.fontCaption + 1
        font.features: { "tnum": 1 }
        Layout.preferredWidth: 42
    }
}
