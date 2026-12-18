import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings

// Selectable chip, used for refresh rates, categories and quick choices.
Button {
    id: chip
    property bool selected: false
    property string iconName: ""
    property color swatch: "transparent"
    hoverEnabled: true
    implicitHeight: Theme.controlHeight - 4
    leftPadding: 14
    rightPadding: 14
    background: Rectangle {
        radius: Theme.radiusSmall
        color: chip.selected ? Theme.accentSoft
             : chip.down ? Theme.controlPressed
             : (chip.hovered || chip.activeFocus) ? Theme.controlHover : Theme.control
        border.width: chip.selected || chip.visualFocus ? 1 : 0
        border.color: chip.visualFocus && !chip.selected ? Theme.textStrong : Theme.accent
        Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    }
    contentItem: RowLayout {
        spacing: 8
        Rectangle {
            visible: chip.swatch.a > 0
            Layout.preferredWidth: 16
            Layout.preferredHeight: 16
            radius: 8
            color: chip.swatch
        }
        Icon {
            visible: chip.iconName.length > 0
            name: chip.iconName
            size: 16
            color: chip.selected ? Theme.accent : Theme.textSecondary
        }
        Text {
            text: chip.text
            color: chip.selected ? Theme.accent : (chip.enabled ? Theme.text : Theme.textDisabled)
            font.pointSize: Theme.fontBody - 1
            font.weight: chip.selected ? Font.DemiBold : Font.Normal
            Layout.alignment: Qt.AlignVCenter
        }
    }
    onClicked: OverlayController.playActivationSound()
}
