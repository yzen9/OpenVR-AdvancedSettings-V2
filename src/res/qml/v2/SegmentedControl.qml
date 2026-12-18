import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import ovras.advsettings

// Pill shaped segmented selector. model: array of strings.
Rectangle {
    id: seg
    property var model: []
    property int currentIndex: 0
    property real segmentHeight: Theme.controlHeight - 6
    signal activated(int index)

    implicitHeight: segmentHeight + 8
    implicitWidth: row.implicitWidth + 8
    radius: Theme.radiusSmall + 4
    color: Theme.control

    Rectangle {
        id: highlight
        property Item target: repeater.count > seg.currentIndex && seg.currentIndex >= 0
                              ? repeater.itemAt(seg.currentIndex) : null
        visible: target !== null
        x: target ? row.x + target.x : 0
        y: 4
        width: target ? target.width : 0
        height: seg.segmentHeight
        radius: Theme.radiusSmall + 1
        color: Theme.accent
        Behavior on x { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }
        Behavior on width { NumberAnimation { duration: Theme.durationNormal; easing.type: Easing.OutCubic } }
    }

    Row {
        id: row
        x: 4
        y: 4
        spacing: 2
        Repeater {
            id: repeater
            model: seg.model
            delegate: Button {
                id: segButton
                height: seg.segmentHeight
                leftPadding: 18
                rightPadding: 18
                hoverEnabled: true
                property bool selected: index === seg.currentIndex
                background: Rectangle {
                    radius: Theme.radiusSmall + 1
                    color: !segButton.selected && (segButton.hovered || segButton.activeFocus)
                           ? Theme.controlHover : "transparent"
                }
                contentItem: Text {
                    text: modelData
                    color: segButton.selected ? Theme.onAccent : Theme.textSecondary
                    font.pointSize: Theme.fontBody - 1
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
