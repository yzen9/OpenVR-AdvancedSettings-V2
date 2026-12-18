import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// Stack of short notifications at the bottom right of the window.
// severity: 0 info, 1 success, 2 warning, 3 error
Item {
    id: host
    property int maxToasts: 3
    property int timeoutMs: 4200

    function show(message, severity) {
        if (!Theme.notificationsEnabled && severity < 3) {
            return
        }
        toasts.append({ "message": message, "severity": severity, "uid": Date.now() + Math.random() })
        while (toasts.count > maxToasts) {
            toasts.remove(0)
        }
    }

    ListModel { id: toasts }

    Column {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: 28
        anchors.bottomMargin: 28
        spacing: 10

        Repeater {
            model: toasts
            delegate: Rectangle {
                id: toast
                required property int index
                required property string message
                required property int severity
                readonly property color tone: severity === 1 ? Theme.success
                                            : severity === 2 ? Theme.warning
                                            : severity === 3 ? Theme.danger : Theme.accent
                width: Math.min(520, Math.max(300, toastText.implicitWidth + 90))
                height: toastRow.implicitHeight + 26
                radius: Theme.radius
                color: Theme.cardRaised
                border.width: 1
                border.color: Theme.withAlpha(tone, 0.5)
                opacity: 0
                Component.onCompleted: appear.start()

                NumberAnimation on opacity {
                    id: appear
                    running: false
                    from: 0; to: 1
                    duration: Theme.durationNormal
                }

                Rectangle {
                    width: 4
                    radius: 2
                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    height: parent.height - 22
                    color: toast.tone
                }

                RowLayout {
                    id: toastRow
                    anchors.fill: parent
                    anchors.leftMargin: 24
                    anchors.rightMargin: 14
                    spacing: 12
                    Icon {
                        name: toast.severity === 1 ? "success" : toast.severity === 2 ? "alert"
                            : toast.severity === 3 ? "error" : "info"
                        color: toast.tone
                        size: 22
                    }
                    Text {
                        id: toastText
                        Layout.fillWidth: true
                        text: toast.message
                        color: Theme.text
                        font.pointSize: Theme.fontBody - 1
                        wrapMode: Text.WordWrap
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: toasts.remove(toast.index)
                }

                Timer {
                    running: true
                    interval: host.timeoutMs
                    onTriggered: {
                        if (toast.index >= 0 && toast.index < toasts.count) {
                            toasts.remove(toast.index)
                        }
                    }
                }
            }
        }
    }
}
