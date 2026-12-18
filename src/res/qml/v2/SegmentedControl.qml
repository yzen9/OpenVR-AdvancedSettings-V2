import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import ovras.advsettings

// Exclusive choice between a few options. model: array of strings.
// style "segments": compact selector for a setting (selected segment is a
// raised neutral surface). style "tabs": page sub-navigation, text labels
// with an underline under the current one.
Item {
    id: seg
    property var model: []
    property int currentIndex: 0
    property string style: "segments"
    property real segmentHeight: Theme.controlHeight - 6
    signal activated(int index)

    readonly property bool tabs: style === "tabs"

    implicitHeight: tabs ? Theme.controlHeight : segmentHeight + 6
    implicitWidth: row.implicitWidth + (tabs ? 0 : 6)

    Rectangle {
        visible: !seg.tabs
        anchors.fill: parent
        radius: Theme.radiusSmall + 1
        color: Theme.control
    }
    // Tabs sit on a full-width hairline, drawn by TabPage.

    Rectangle {
        id: highlight
        property Item target: repeater.count > seg.currentIndex && seg.currentIndex >= 0
                              ? repeater.itemAt(seg.currentIndex) : null
        visible: target !== null
        x: target ? row.x + target.x : 0
        y: seg.tabs ? seg.height - 2 : 3
        width: target ? target.width : 0
        height: seg.tabs ? 2 : seg.segmentHeight
        radius: seg.tabs ? 1 : Theme.radiusSmall
        color: seg.tabs ? Theme.accent : (Theme.isLight ? Theme.card : Theme.controlPressed)
        border.width: seg.tabs ? 0 : 1
        border.color: Theme.cardBorder
        Behavior on x { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }
        Behavior on width { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }
    }

    Row {
        id: row
        x: seg.tabs ? 0 : 3
        y: seg.tabs ? 0 : 3
        spacing: seg.tabs ? 24 : 0
        Repeater {
            id: repeater
            model: seg.model
            delegate: Button {
                id: segButton
                required property var modelData
                required property int index
                height: seg.tabs ? seg.height : seg.segmentHeight
                leftPadding: seg.tabs ? 0 : 16
                rightPadding: seg.tabs ? 0 : 16
                hoverEnabled: true
                property bool selected: index === seg.currentIndex
                background: Rectangle {
                    radius: Theme.radiusSmall
                    color: "transparent"
                    border.width: segButton.visualFocus ? 2 : 0
                    border.color: Theme.accent
                }
                contentItem: Text {
                    text: segButton.modelData
                    color: segButton.selected ? Theme.textStrong
                         : segButton.hovered ? Theme.text : Theme.textSecondary
                    font.pointSize: Theme.fontBody - (seg.tabs ? 0 : 1)
                    font.weight: segButton.selected ? Font.DemiBold : Font.Normal
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                onClicked: {
                    if (seg.currentIndex !== index) {
                        OverlayController.playActivationSound()
                        seg.currentIndex = index
                        seg.activated(index)
                    }
                }
            }
        }
    }
}
