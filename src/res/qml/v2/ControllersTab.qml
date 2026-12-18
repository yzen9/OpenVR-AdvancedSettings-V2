import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import "../steamvr_page"
import "../utilities_page"
import ".."

// Controllers, trackers and input: device state, haptics test, bindings,
// SteamVR input options and the keyboard/media utilities.
TabPage {
    id: controllersTab
    title: qsTr("Controllers")
    subtitle: {
        var c = DiagnosticsTabController.controllerCount
        var t = DiagnosticsTabController.trackerCount
        if (c === 0 && t === 0) return qsTr("Controllers, trackers, bindings and input utilities")
        var cs = c === 1 ? qsTr("1 controller") : qsTr("%1 controllers").arg(c)
        if (t === 0) return qsTr("%1 connected").arg(cs)
        var ts = t === 1 ? qsTr("1 tracker") : qsTr("%1 trackers").arg(t)
        return qsTr("%1 and %2 connected").arg(cs).arg(ts)
    }
    tabs: [qsTr("Devices"), qsTr("SteamVR input"), qsTr("Utilities")]

    function trackingText(dev) {
        if (!dev.connected) return qsTr("Disconnected")
        return dev.tracking === "ok" ? qsTr("Tracking")
             : dev.tracking === "outOfRange" ? qsTr("Out of range")
             : dev.tracking === "calibrating" ? qsTr("Calibrating")
             : dev.tracking === "rotationOnly" ? qsTr("Rotation only")
             : qsTr("Not tracking")
    }

    function ofType(type) {
        return DiagnosticsTabController.devices.filter(function(d) { return d.type === type })
    }

    ScrollPage {
        // ------------------------------------------------ controllers
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: Theme.spacing
            rowSpacing: Theme.spacing

            Repeater {
                model: controllersTab.ofType("controller")
                delegate: Card {
                    id: controllerCard
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    readonly property int hand: modelData.role === "left" ? 0 : modelData.role === "right" ? 1 : -1
                    title: hand === 0 ? qsTr("Left controller")
                         : hand === 1 ? qsTr("Right controller") : qsTr("Controller")
                    subtitle: modelData.model.length > 0 ? modelData.model : modelData.name
                    iconName: "controller"
                    active: modelData.connected && modelData.tracking === "ok"
                    headerTrailing: [
                        StatusPill {
                            compact: true
                            status: !controllerCard.modelData.connected ? "error"
                                  : controllerCard.modelData.tracking === "ok" ? "ok" : "warn"
                            text: controllersTab.trackingText(controllerCard.modelData)
                        }
                    ]

                    SettingRow {
                        divider: false
                        label: qsTr("Battery")
                        description: modelData.battery < 0 ? qsTr("This controller doesn't report its battery")
                                   : modelData.charging ? qsTr("Charging") : qsTr("On battery")
                        BatteryIndicator {
                            visible: modelData.battery >= 0
                            level: modelData.battery
                            charging: modelData.charging
                        }
                    }
                    SettingRow {
                        label: qsTr("Serial number")
                        Text {
                            text: modelData.serial.length > 0 ? modelData.serial : "–"
                            color: Theme.textSecondary
                            font.pointSize: Theme.fontBody - 1
                        }
                    }
                    SettingRow {
                        visible: controllerCard.hand >= 0
                        label: qsTr("Vibration test")
                        description: qsTr("Sends a short pulse to check the haptics motor")
                        MyPushButton {
                            text: qsTr("Vibrate")
                            iconName: "haptics"
                            enabled: controllerCard.modelData.connected
                            onClicked: {
                                if (!OverlayController.testHaptics(controllerCard.hand)) {
                                    root.toast(qsTr("SteamVR didn't accept the vibration request."), 2)
                                }
                            }
                        }
                    }
                }
            }
        }

        Card {
            visible: controllersTab.ofType("controller").length === 0
            title: qsTr("No controllers")
            subtitle: DiagnosticsTabController.steamVRConnected
                      ? qsTr("Turn on your controllers, they appear here as soon as SteamVR sees them.")
                      : qsTr("Start SteamVR to see your controllers.")
            iconName: "controller"
        }

        // ------------------------------------------------ trackers
        Card {
            visible: controllersTab.ofType("tracker").length > 0
            title: qsTr("Trackers")
            subtitle: qsTr("Body and object trackers reported by SteamVR")
            iconName: "tracker"
            Repeater {
                model: controllersTab.ofType("tracker")
                delegate: SettingRow {
                    required property var modelData
                    required property int index
                    divider: index > 0
                    iconName: "tracker"
                    label: modelData.name
                    description: controllersTab.trackingText(modelData)
                    BatteryIndicator {
                        visible: modelData.battery >= 0
                        level: modelData.battery
                        charging: modelData.charging
                    }
                }
            }
        }

        // ------------------------------------------------ bindings
        Card {
            title: qsTr("Bindings")
            subtitle: qsTr("Controller bindings are edited in SteamVR's own binding interface")
            iconName: "keyboard"

            SettingRow {
                divider: false
                label: qsTr("Advanced Settings bindings")
                description: qsTr("Actions such as space drag, turning and push-to-talk")
                MyPushButton {
                    text: qsTr("Edit")
                    iconName: "external"
                    onClicked: SteamVRTabController.launchBindingUI()
                }
            }
            SettingRow {
                visible: PerformanceTabController.sceneApplication.length > 0
                label: qsTr("Current game: %1").arg(PerformanceTabController.sceneApplication)
                description: qsTr("Opens the bindings of the application that is running")
                MyPushButton {
                    text: qsTr("Edit")
                    iconName: "external"
                    onClicked: SteamVRTabController.launchBindingUI(SteamVRTabController.getSceneAppID())
                }
            }
            SettingRow {
                label: qsTr("Per-application bindings")
                description: qsTr("Restore the bindings you saved for each game when it starts")
                Toggle {
                    value: SteamVRTabController.perAppBindEnabled
                    onUserToggled: function(on) { SteamVRTabController.setPerAppBindEnabled(on, true) }
                }
            }
        }
    }

    SteamVRPage {
        stackView: mainView
        embedded: true
    }

    UtilitiesPage {
        stackView: mainView
        embedded: true
    }
}
