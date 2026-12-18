import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// Coloured status capsule: "ok", "warn", "error", "info", "off".
Rectangle {
    id: pill
    property string status: "ok"
    property string text: ""
    property bool compact: false

    readonly property color tone: status === "ok" ? Theme.success
                                : status === "warn" ? Theme.warning
                                : status === "error" ? Theme.danger
                                : status === "info" ? Theme.accent
                                : Theme.textMuted

    implicitHeight: compact ? 26 : 32
    implicitWidth: row.implicitWidth + (compact ? 18 : 24)
    radius: height / 2
    color: Theme.withAlpha(tone, Theme.isLight ? 0.12 : 0.15)

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: 8
        Rectangle {
            Layout.preferredWidth: 8
            Layout.preferredHeight: 8
            radius: 4
            color: pill.tone
        }
        Text {
            text: pill.text
            color: pill.status === "off" ? Theme.textMuted : pill.tone
            font.pointSize: pill.compact ? Theme.fontCaption : Theme.fontCaption + 1
            font.weight: Font.DemiBold
        }
    }
}
