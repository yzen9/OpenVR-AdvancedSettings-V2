import QtQuick 2.7
import QtQuick.Controls.Basic
import ovras.advsettings
import "." // QTBUG-34418, singletons require explicit import to load qmldir file
// Needed for OverlayControllers in the default folder.
import ".."
import QtQuick.Layouts 1.3

// Switch: label on the left, switch on the right.
// When given extra width (Layout.fillWidth) the switch sits at the far right.
CheckBox {
    id: myToggle
    tristate: false
    hoverEnabled: true
    spacing: 14
    leftPadding: 0
    rightPadding: 0
    // Keep the switch from touching whatever follows it in a row.
    Layout.rightMargin: 12

    property color onColor: Theme.accent

    implicitWidth: contentItem.implicitWidth
    implicitHeight: Math.max(Theme.controlHeight - 8, 32)

    indicator: Rectangle {
        implicitWidth: 46
        implicitHeight: 26
        x: myToggle.width - width - myToggle.rightPadding
        y: myToggle.height / 2 - height / 2
        radius: implicitHeight / 2
        color: !myToggle.enabled ? Theme.withAlpha(Theme.track, 0.6)
             : myToggle.checked ? myToggle.onColor
             : ((myToggle.activeFocus || myToggle.hovered) ? Theme.controlHover : Theme.track)
        // Keyboard focus ring; pointer hover only changes the fill.
        border.width: myToggle.visualFocus ? 2 : 0
        border.color: Theme.textStrong
        Behavior on color { ColorAnimation { duration: Theme.durationFast } }

        Rectangle {
            id: thumb
            width: 20
            height: 20
            radius: 10
            color: !myToggle.enabled ? Theme.textDisabled
                 : myToggle.checked ? Theme.onAccent : (Theme.isLight ? "white" : Theme.text)
            y: (parent.height - height) / 2
            x: myToggle.checked ? (parent.width - width - 3) : 3
            Behavior on x {
                NumberAnimation { duration: Theme.durationFast; easing.type: Easing.OutCubic }
            }
        }
    }

    contentItem: MyText {
        text: myToggle.text
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignVCenter
        leftPadding: 0
        // The control sizes contentItem to its full width, reserve the switch area.
        rightPadding: myToggle.indicator.width + (text.length > 0 ? myToggle.spacing : 0)
        elide: Text.ElideRight
        color: myToggle.enabled ? Theme.text : Theme.textDisabled
    }

    background: Rectangle {
        color: "transparent"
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
