import QtQuick
import QtQuick.Controls.Basic
import ovras.advsettings

// Small round "i" button that reveals extra information.
Button {
    id: info
    property bool open: false
    implicitWidth: 26
    implicitHeight: 26
    padding: 0
    hoverEnabled: true
    background: Rectangle {
        radius: width / 2
        color: info.open ? Theme.accentSoft
             : (info.hovered || info.activeFocus) ? Theme.controlHover : "transparent"
    }
    contentItem: Item {
        Icon {
            anchors.centerIn: parent
            name: "info"
            size: 18
            strokeWidth: 1.8
            color: info.open || info.hovered ? Theme.accent : Theme.textMuted
        }
    }
    onClicked: OverlayController.playFocusChangedSound()
}
