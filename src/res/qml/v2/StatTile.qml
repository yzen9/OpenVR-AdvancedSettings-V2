import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// Numeric readout: label, value with unit, optional reference line.
// No panel of its own, readouts are placed side by side inside a Card.
// The value only takes a colour when it needs attention.
Item {
    id: tile
    property string label: ""
    property string value: "–"
    property string unit: ""
    property string note: ""
    // Kept for callers; readouts carry no icon.
    property string iconName: ""
    // "warn", "error" or "" (also accepts "ok", shown neutral)
    property string status: ""
    // 0..1 fill of the reference bar, negative hides it
    property real ratio: -1
    // Shown instead of the value when the runtime doesn't report it.
    property bool available: true

    readonly property color tone: status === "warn" ? Theme.warning
                                : status === "error" ? Theme.danger
                                : Theme.textStrong

    Layout.fillWidth: true
    implicitWidth: 160
    implicitHeight: col.implicitHeight

    ColumnLayout {
        id: col
        anchors.left: parent.left
        anchors.right: parent.right
        spacing: 4

        Text {
            Layout.fillWidth: true
            text: tile.label
            color: Theme.textSecondary
            font.pointSize: Theme.fontCaption
            elide: Text.ElideRight
        }

        RowLayout {
            spacing: 5
            Text {
                text: tile.available ? tile.value : qsTr("Not reported")
                color: tile.available ? tile.tone : Theme.textMuted
                font.pointSize: tile.available ? Theme.fontHeadline : Theme.fontBody
                font.weight: tile.available ? Font.DemiBold : Font.Normal
                font.features: { "tnum": 1 }
            }
            Text {
                visible: tile.available && tile.unit.length > 0
                Layout.alignment: Qt.AlignBaseline
                text: tile.unit
                color: Theme.textMuted
                font.pointSize: Theme.fontBody - 1
            }
        }

        Rectangle {
            visible: tile.available && tile.ratio >= 0
            Layout.fillWidth: true
            Layout.preferredHeight: 4
            Layout.topMargin: 2
            radius: 2
            color: Theme.track
            Rectangle {
                width: parent.width * Math.max(0, Math.min(1, tile.ratio))
                height: parent.height
                radius: 2
                color: tile.status === "warn" || tile.status === "error" ? tile.tone : Theme.textSecondary
            }
        }

        Text {
            Layout.fillWidth: true
            visible: tile.note.length > 0
            text: tile.note
            color: Theme.textMuted
            font.pointSize: Theme.fontCaption
            elide: Text.ElideRight
        }
    }
}
