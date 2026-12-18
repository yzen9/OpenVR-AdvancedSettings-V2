import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "." // QTBUG-34418, singletons require explicit import to load qmldir file
import "../v2"
// Button With a background
Button {
    id: pushButton
    // Overload this
    // Empty string = no icon
    property string iconPath: ""
    // V2 vector icon name (see v2/icons.js)
    property string iconName: ""
    // "secondary" (default), "primary", "danger" or "ghost"
    property string kind: "secondary"

    property bool activationSoundEnabled: true
    hoverEnabled: true
    leftPadding: 20
    rightPadding: 20
    topPadding: 8
    bottomPadding: 8
    implicitHeight: Math.max(Theme.controlHeight, implicitContentHeight + topPadding + bottomPadding)

    readonly property color baseColor: kind === "primary" ? Theme.accent
                                     : kind === "danger" ? Theme.withAlpha(Theme.danger, 0.16)
                                     : kind === "ghost" ? "transparent" : Theme.control
    readonly property color hoverColor: kind === "primary" ? Theme.accentHover
                                      : kind === "danger" ? Theme.withAlpha(Theme.danger, 0.26)
                                      : Theme.controlHover
    readonly property color labelColor: !enabled ? Theme.textDisabled
                                      : kind === "primary" ? Theme.onAccent
                                      : kind === "danger" ? Theme.danger
                                      : (activeFocus || hovered) ? Theme.textStrong : Theme.text

    contentItem: RowLayout {
        spacing: 8
        Icon {
            visible: pushButton.iconName.length > 0
            name: pushButton.iconName
            size: 20
            color: pushButton.labelColor
            Layout.alignment: Qt.AlignVCenter
        }
        MyText {
            Layout.fillWidth: true
            horizontalAlignment: pushButton.iconName.length > 0 && pushButton.text.length > 0
                                 ? Text.AlignLeft : Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: pushButton.text
            visible: text.length > 0
            color: pushButton.labelColor
            font.pointSize: Theme.fontBody - 1
            font.weight: pushButton.kind === "primary" ? Font.DemiBold : Font.Medium
            elide: Text.ElideRight
        }
    }
    background: Rectangle {
        radius: Theme.radiusSmall
        color: !pushButton.enabled ? (pushButton.kind === "ghost" ? "transparent" : Theme.withAlpha(Theme.control, 0.6))
             : pushButton.down ? (pushButton.kind === "primary" ? Theme.accentHover : Theme.controlPressed)
             : (pushButton.activeFocus || pushButton.hovered) ? pushButton.hoverColor : pushButton.baseColor
        border.width: pushButton.kind === "ghost" ? 1 : 0
        border.color: Theme.cardBorder
        Behavior on color { ColorAnimation { duration: Theme.durationFast } }
    }

    Image {
        visible: iconPath.length > 0
        source: iconPath
        height: parent.height
        width: height
    }

    onHoveredChanged: {
        if (hovered && !(Window.activeFocusItem && Window.activeFocusItem.keyBoardUID !== undefined)) {
            forceActiveFocus()
        } else {
            focus = false
        }
    }

    onClicked: {
        if (activationSoundEnabled) {
            OverlayController.playActivationSound()
        }
    }
}
