import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// Inline status: a small dot and a word. "ok", "warn", "error", "info", "off".
// Only used where the state isn't already obvious from the content.
Item {
    id: pill
    property string status: "ok"
    property string text: ""
    property bool compact: false

    readonly property color tone: status === "ok" ? Theme.success
                                : status === "warn" ? Theme.warning
                                : status === "error" ? Theme.danger
                                : status === "info" ? Theme.accent
                                : Theme.textMuted

    implicitHeight: row.implicitHeight
    implicitWidth: row.implicitWidth

    RowLayout {
        id: row
        anchors.verticalCenter: parent.verticalCenter
        spacing: 7
        Rectangle {
            Layout.preferredWidth: 7
            Layout.preferredHeight: 7
            Layout.alignment: Qt.AlignVCenter
            radius: 3.5
            color: pill.tone
        }
        Text {
            text: pill.text
            color: pill.status === "off" ? Theme.textMuted : Theme.textSecondary
            font.pointSize: Theme.fontCaption + (pill.compact ? 0 : 0.5)
            font.weight: Font.Medium
        }
    }
}
