import QtQuick 2.7
import QtQuick.Controls.Basic
import ovras.advsettings
import "." // QTBUG-34418, singletons require explicit import to load qmldir file
import "../v2"


ComboBox {
    id: myComboBox
    hoverEnabled: true
    leftPadding: 16
    rightPadding: 40
    topPadding: 6
    bottomPadding: 6
    implicitHeight: Math.max(Theme.controlHeight, 40)
    background: Rectangle {
        radius: Theme.radiusSmall
        color: myComboBox.pressed || myComboBox.popup.visible ? Theme.controlPressed
             : ((myComboBox.activeFocus || myComboBox.hovered) ? Theme.controlHover : Theme.control)
        border.width: myComboBox.popup.visible ? 1.5 : 0
        border.color: Theme.accent
    }

    contentItem: MyText {
        leftPadding: 0
        rightPadding: 0
        text: parent.displayText
        color: parent.enabled ? Theme.textStrong : Theme.textDisabled
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    delegate: ItemDelegate {
        width: myComboBox.width
        text: modelData
        hoverEnabled: true
        leftPadding: 16
        rightPadding: 16
        height: Math.max(Theme.controlHeight, 40)
        contentItem: MyText {
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignVCenter
            text: parent.text
            elide: Text.ElideRight
            color: !parent.enabled ? Theme.textDisabled
                 : myComboBox.currentIndex === index ? Theme.accent : Theme.text
            font.weight: myComboBox.currentIndex === index ? Font.DemiBold : Font.Normal
        }
        background: Rectangle {
            radius: Theme.radiusSmall
            color: parent.pressed ? Theme.accentSoft : (parent.hovered ? Theme.controlHover : "transparent")
        }
    }

    indicator: Icon {
        x: myComboBox.width - width - 12
        y: myComboBox.topPadding + (myComboBox.availableHeight - height) / 2
        name: "chevronDown"
        size: 20
        color: myComboBox.enabled ? Theme.textSecondary : Theme.textDisabled
        rotation: myComboBox.popup.visible ? 180 : 0
        Behavior on rotation { NumberAnimation { duration: Theme.durationFast } }
    }

    onHoveredChanged: {
        if (hovered && !(Window.activeFocusItem && Window.activeFocusItem.keyBoardUID !== undefined)) {
            forceActiveFocus()
        }
    }

    onActivated: {
		if (activeFocus) {
			OverlayController.playActivationSound()
		}
    }

    Component.onCompleted: {
        popup.background.color = Qt.binding(function() { return Theme.cardRaised })
        popup.background.radius = Qt.binding(function() { return Theme.radiusSmall + 2 })
        popup.background.border.width = 1
        popup.background.border.color = Qt.binding(function() { return Theme.cardBorder })
        popup.padding = 6
    }
    Connections {
    target: OverlayController 
    }
}
