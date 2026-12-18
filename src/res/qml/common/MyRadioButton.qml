import QtQuick 2.7
import QtQuick.Controls.Basic
import ovras.advsettings
import "." // QTBUG-34418, singletons require explicit import to load qmldir file

RadioButton {
    id: myRadioButton
    hoverEnabled: true
    spacing: 10
    indicator: Rectangle {
        implicitWidth: 26
        implicitHeight: 26
        x: myRadioButton.leftPadding
        y: myRadioButton.height / 2 - height / 2
        radius: 13
        color: (myRadioButton.activeFocus || myRadioButton.hovered) ? Theme.controlHover : Theme.control
        border.width: 2
        border.color: myRadioButton.checked ? (myRadioButton.enabled ? Theme.accent : Theme.textDisabled) : Theme.track
        Rectangle {
            anchors.centerIn: parent
            width: 12
            height: 12
            radius: 6
            color: myRadioButton.enabled ? Theme.accent : Theme.textDisabled
            visible: myRadioButton.checked
        }
    }
    contentItem: MyText {
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignVCenter
        leftPadding: myRadioButton.indicator.width + myRadioButton.spacing
        text: parent.text
        color: parent.enabled ? Theme.text : Theme.textDisabled
    }
    onHoveredChanged: {
        if (hovered && !(Window.activeFocusItem && Window.activeFocusItem.keyBoardUID !== undefined)) {
            forceActiveFocus()
        } else {
            focus = false
        }
    }

    onClicked: {
		OverlayController.playActivationSound()
    }
    Connections {
    target: OverlayController 
    }
}
