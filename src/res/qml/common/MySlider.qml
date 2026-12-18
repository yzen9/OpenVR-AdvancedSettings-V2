import QtQuick 2.7
import QtQuick.Controls.Basic
import ovras.advsettings
import "." // QTBUG-34418, singletons require explicit import to load qmldir file

Slider {
    id: mySlider
    snapMode: Slider.SnapAlways
    wheelEnabled: false
    hoverEnabled: true
    to: 1.0
    from: 0.0
    leftPadding: 14
    rightPadding: 14
    topPadding: 10
    bottomPadding: 10
    implicitHeight: Math.max(Theme.controlHeight, 40)

    property color fillColor: Theme.accent

    background: Item {
        x: mySlider.leftPadding
        y: mySlider.topPadding + mySlider.availableHeight / 2 - height / 2
        implicitWidth: 200
        implicitHeight: 8
        width: mySlider.availableWidth
        height: 8
        Rectangle {
            anchors.fill: parent
            radius: 4
            color: Theme.track
        }
        Rectangle {
            width: mySlider.visualPosition * parent.width
            height: parent.height
            radius: 4
            color: mySlider.enabled ? mySlider.fillColor : Theme.textDisabled
        }
    }

    handle: Rectangle {
        x: mySlider.leftPadding + mySlider.visualPosition * (mySlider.availableWidth - width)
        y: mySlider.topPadding + mySlider.availableHeight / 2 - height / 2
        implicitWidth: 26
        implicitHeight: 26
        radius: 13
        color: mySlider.pressed ? Theme.mix(Theme.textStrong, Theme.accent, 0.15) : (Theme.isLight ? "white" : Theme.textStrong)
        border.width: (mySlider.activeFocus || mySlider.hovered || mySlider.pressed) ? 4 : 2
        border.color: mySlider.enabled ? Theme.accent : Theme.textDisabled
        Behavior on border.width { NumberAnimation { duration: Theme.durationFast } }
    }

    onHoveredChanged: {
        if (hovered && !(Window.activeFocusItem && Window.activeFocusItem.keyBoardUID !== undefined)) {
            forceActiveFocus()
        } else {
            focus = false
        }
    }
}
