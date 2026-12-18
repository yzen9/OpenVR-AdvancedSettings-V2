import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"

// Confirmation for sensitive actions. Call ask(title, text, confirmText,
// danger, callback); the callback runs only if the user confirms.
Popup {
    id: confirm
    property string title: ""
    property string text: ""
    property string confirmText: qsTr("Confirm")
    property bool danger: false
    property var callback: null

    function ask(t, body, confirmLabel, isDanger, cb) {
        title = t
        text = body
        confirmText = confirmLabel || qsTr("Confirm")
        danger = !!isDanger
        callback = cb
        open()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: parent ? parent.width : 800
    height: parent ? parent.height : 600
    modal: true
    padding: 0
    closePolicy: Popup.CloseOnEscape
    background: Rectangle { color: Qt.rgba(0, 0, 0, 0.55) }

    contentItem: Item {
        MouseArea { anchors.fill: parent; onClicked: confirm.close() }

        Rectangle {
            anchors.centerIn: parent
            width: 620
            height: dialogColumn.implicitHeight + 56
            radius: Theme.radius + 4
            color: Theme.cardRaised
            border.width: 1
            border.color: Theme.cardBorder
            MouseArea { anchors.fill: parent }

            ColumnLayout {
                id: dialogColumn
                anchors.fill: parent
                anchors.margins: 28
                spacing: 16

                RowLayout {
                    spacing: 14
                    Rectangle {
                        Layout.preferredWidth: 44
                        Layout.preferredHeight: 44
                        radius: 22
                        color: Theme.withAlpha(confirm.danger ? Theme.danger : Theme.accent, 0.15)
                        Icon {
                            anchors.centerIn: parent
                            name: confirm.danger ? "alert" : "help"
                            color: confirm.danger ? Theme.danger : Theme.accent
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: confirm.title
                        color: Theme.textStrong
                        font.pointSize: Theme.fontTitle
                        font.weight: Font.DemiBold
                        wrapMode: Text.WordWrap
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: confirm.text
                    color: Theme.textSecondary
                    font.pointSize: Theme.fontBody - 1
                    wrapMode: Text.WordWrap
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    spacing: 12
                    Item { Layout.fillWidth: true }
                    MyPushButton {
                        text: qsTr("Cancel")
                        kind: "ghost"
                        onClicked: confirm.close()
                    }
                    MyPushButton {
                        text: confirm.confirmText
                        kind: confirm.danger ? "danger" : "primary"
                        onClicked: {
                            var cb = confirm.callback
                            confirm.close()
                            if (cb) cb()
                        }
                    }
                }
            }
        }
    }
}
