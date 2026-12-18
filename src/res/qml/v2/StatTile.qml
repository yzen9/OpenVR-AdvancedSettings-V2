import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// Metric tile: label, large value with unit, optional budget bar and note.
Item {
    id: tile
    property string label: ""
    property string value: "–"
    property string unit: ""
    property string note: ""
    property string iconName: ""
    // "ok", "warn", "error" or "" for neutral
    property string status: ""
    // 0..1 fill of the bar, negative hides it
    property real ratio: -1

    readonly property color tone: status === "ok" ? Theme.success
                                : status === "warn" ? Theme.warning
                                : status === "error" ? Theme.danger
                                : Theme.accent

    Layout.fillWidth: true
    implicitWidth: 220
    implicitHeight: col.implicitHeight + Theme.cardPadding * 2

    Rectangle {
        visible: Theme.cardStyle === 0 && Theme.shadow.a > 0
        anchors.fill: parent
        anchors.topMargin: 3
        anchors.bottomMargin: -3
        radius: Theme.radius
        color: Theme.shadow
    }
    Rectangle {
        anchors.fill: parent
        radius: Theme.radius
        color: Theme.card
        border.width: Theme.cardStyle === 2 ? 0 : 1
        border.color: Theme.cardBorder
    }

    ColumnLayout {
        id: col
        anchors.fill: parent
        anchors.margins: Theme.cardPadding
        spacing: 8

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Icon {
                visible: tile.iconName.length > 0
                name: tile.iconName
                size: 18
                strokeWidth: 1.8
                color: Theme.textMuted
            }
            Text {
                Layout.fillWidth: true
                text: tile.label
                color: Theme.textMuted
                font.pointSize: Theme.fontCaption
                font.weight: Font.DemiBold
                font.capitalization: Font.AllUppercase
                font.letterSpacing: 0.6
                elide: Text.ElideRight
            }
            Rectangle {
                visible: tile.status.length > 0
                Layout.preferredWidth: 8
                Layout.preferredHeight: 8
                radius: 4
                color: tile.tone
            }
        }

        RowLayout {
            spacing: 6
            Text {
                text: tile.value
                color: Theme.textStrong
                font.pointSize: Theme.fontHeadline
                font.weight: Font.DemiBold
                font.features: { "tnum": 1 }
            }
            Text {
                visible: tile.unit.length > 0
                Layout.alignment: Qt.AlignBaseline
                text: tile.unit
                color: Theme.textMuted
                font.pointSize: Theme.fontBody
            }
        }

        Rectangle {
            visible: tile.ratio >= 0
            Layout.fillWidth: true
            Layout.preferredHeight: 6
            radius: 3
            color: Theme.track
            Rectangle {
                width: parent.width * Math.max(0, Math.min(1, tile.ratio))
                height: parent.height
                radius: 3
                color: tile.tone
                Behavior on width { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: tile.note.length > 0
            text: tile.note
            color: Theme.textSecondary
            font.pointSize: Theme.fontCaption
            elide: Text.ElideRight
        }
    }
}
