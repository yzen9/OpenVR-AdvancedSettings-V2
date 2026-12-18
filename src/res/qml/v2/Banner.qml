import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// Inline message: icon, text and optional actions on the right.
Rectangle {
    id: banner
    // "info", "ok", "warn", "error", "accent"
    property string tone: "info"
    property string iconName: tone === "ok" ? "success" : tone === "warn" ? "alert"
                            : tone === "error" ? "error" : tone === "accent" ? "sparkle" : "info"
    property string title: ""
    property string text: ""
    default property alias actions: actionRow.data

    readonly property color toneColor: tone === "ok" ? Theme.success
                                     : tone === "warn" ? Theme.warning
                                     : tone === "error" ? Theme.danger
                                     : Theme.accent

    Layout.fillWidth: true
    implicitHeight: layout.implicitHeight + 28
    radius: Theme.radius
    color: Theme.withAlpha(toneColor, Theme.isLight ? 0.09 : 0.11)
    border.width: 1
    border.color: Theme.withAlpha(toneColor, 0.35)

    RowLayout {
        id: layout
        anchors.fill: parent
        anchors.leftMargin: 18
        anchors.rightMargin: 14
        anchors.topMargin: 14
        anchors.bottomMargin: 14
        spacing: 14

        Icon {
            Layout.alignment: Qt.AlignTop
            name: banner.iconName
            color: banner.toneColor
            size: 24
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3
            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: banner.title
                color: Theme.textStrong
                font.pointSize: Theme.fontBody
                font.weight: Font.DemiBold
                wrapMode: Text.WordWrap
            }
            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: banner.text
                color: Theme.textSecondary
                font.pointSize: Theme.fontCaption + 0.5
                wrapMode: Text.WordWrap
            }
        }
        RowLayout {
            id: actionRow
            spacing: 8
        }
    }
}
