import QtQuick 2.7
import QtQuick.Controls.Basic
import ovras.advsettings
import "." // QTBUG-34418, singletons require explicit import to load qmldir file
//button without a background
Button {
    id: flatButton
    hoverEnabled: true
    leftPadding: 12
    rightPadding: 12
    topPadding: 6
    bottomPadding: 6
    contentItem: MyText {
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: parent.text
        color: parent.enabled ? ((parent.activeFocus || parent.hovered) ? Theme.textStrong : Theme.text) : Theme.textDisabled
    }
    background: Rectangle {
        color: flatButton.down ? Theme.accentSoft : ((flatButton.activeFocus || flatButton.hovered) ? Theme.controlHover : "transparent")
        border.width: 0
        radius: Theme.radiusSmall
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
}
