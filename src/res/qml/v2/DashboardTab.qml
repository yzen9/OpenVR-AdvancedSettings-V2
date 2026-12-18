import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import ".."

// Overview of the VR environment: runtime, headset, devices, live frame
// timing and display settings. Every value comes from OpenVR, nothing is
// shown when the runtime doesn't report it.
TabPage {
    id: dashboard
    title: qsTr("Dashboard")
    subtitle: PerformanceTabController.sceneApplication.length > 0
              ? qsTr("Now running: %1").arg(PerformanceTabController.sceneApplication)
              : qsTr("Overview of your VR environment")
    tabs: [qsTr("Overview"), qsTr("Quick actions")]

    headerTrailing: [
        StatusPill {
            status: !DiagnosticsTabController.steamVRConnected ? "error"
                  : DiagnosticsTabController.healthLevel === 2 ? "error"
                  : DiagnosticsTabController.healthLevel === 1 ? "warn" : "ok"
            text: !DiagnosticsTabController.steamVRConnected ? qsTr("SteamVR offline")
                : DiagnosticsTabController.healthLevel === 2 ? qsTr("Attention needed")
                : DiagnosticsTabController.healthLevel === 1 ? qsTr("%n warning(s)", "", DiagnosticsTabController.issues.length)
                : qsTr("All systems nominal")
        }
    ]

    function fmt(v, digits) {
        return (v === undefined || isNaN(v)) ? "–" : Number(v).toFixed(digits)
    }

    function stateName(s) {
        return s === 1 ? "ok" : s === 2 ? "warn" : s === 3 ? "error" : ""
    }

    function batteryText(dev) {
        if (dev.battery === undefined || dev.battery < 0) return ""
        return Math.round(dev.battery * 100) + "%" + (dev.charging ? " ⚡" : "")
    }

    function devicesOfType(type) {
        var out = []
        var list = DiagnosticsTabController.devices
        for (var i = 0; i < list.length; ++i) {
            if (list[i].type === type) out.push(list[i])
        }
        return out
    }

    ScrollPage {
        // ---------------------------------------------------- live metrics
        GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: Theme.spacing
            rowSpacing: Theme.spacing

            StatTile {
                label: qsTr("Frame rate")
                iconName: "wave"
                value: PerformanceTabController.statsAvailable ? dashboard.fmt(PerformanceTabController.appFps, 0) : "–"
                unit: qsTr("fps")
                status: dashboard.stateName(PerformanceTabController.performanceState)
                ratio: PerformanceTabController.statsAvailable && PerformanceTabController.refreshRate > 0
                       ? PerformanceTabController.appFps / PerformanceTabController.refreshRate : -1
                note: PerformanceTabController.refreshRate > 0
                      ? qsTr("Target %1 fps").arg(Math.round(PerformanceTabController.refreshRate))
                      : qsTr("Waiting for the headset")
            }
            StatTile {
                label: qsTr("GPU frame time")
                iconName: "gpu"
                value: PerformanceTabController.statsAvailable ? dashboard.fmt(PerformanceTabController.appGpuMs, 1) : "–"
                unit: "ms"
                status: !PerformanceTabController.statsAvailable ? ""
                      : PerformanceTabController.appGpuMs > PerformanceTabController.frameBudgetMs ? "error"
                      : PerformanceTabController.appGpuMs > PerformanceTabController.frameBudgetMs * 0.85 ? "warn" : "ok"
                ratio: PerformanceTabController.statsAvailable && PerformanceTabController.frameBudgetMs > 0
                       ? PerformanceTabController.appGpuMs / PerformanceTabController.frameBudgetMs : -1
                note: PerformanceTabController.frameBudgetMs > 0
                      ? qsTr("Budget %1 ms").arg(dashboard.fmt(PerformanceTabController.frameBudgetMs, 1))
                      : qsTr("No application rendering")
            }
            StatTile {
                label: qsTr("CPU frame time")
                iconName: "cpu"
                value: PerformanceTabController.statsAvailable ? dashboard.fmt(PerformanceTabController.appCpuMs, 1) : "–"
                unit: "ms"
                status: !PerformanceTabController.statsAvailable ? ""
                      : PerformanceTabController.appCpuMs > PerformanceTabController.frameBudgetMs ? "error"
                      : PerformanceTabController.appCpuMs > PerformanceTabController.frameBudgetMs * 0.85 ? "warn" : "ok"
                ratio: PerformanceTabController.statsAvailable && PerformanceTabController.frameBudgetMs > 0
                       ? PerformanceTabController.appCpuMs / PerformanceTabController.frameBudgetMs : -1
                note: PerformanceTabController.statsAvailable ? qsTr("Application render thread") : qsTr("No application rendering")
            }
            StatTile {
                label: qsTr("Reprojection")
                iconName: "refresh"
                value: PerformanceTabController.statsAvailable ? dashboard.fmt(PerformanceTabController.reprojectionRatio * 100, 1) : "–"
                unit: "%"
                status: !PerformanceTabController.statsAvailable ? ""
                      : PerformanceTabController.reprojectionRatio > 0.15 ? "error"
                      : PerformanceTabController.reprojectionRatio > 0.03 ? "warn" : "ok"
                ratio: PerformanceTabController.statsAvailable ? Math.min(1, PerformanceTabController.reprojectionRatio * 4) : -1
                note: qsTr("%n dropped this session", "", PerformanceTabController.droppedFramesSession)
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            // ------------------------------------------------ display
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Display")
                subtitle: PerformanceTabController.hmdModel.length > 0
                          ? PerformanceTabController.hmdManufacturer + " " + PerformanceTabController.hmdModel
                          : qsTr("Headset information unavailable")
                iconName: "headset"
                active: DiagnosticsTabController.hmdConnected

                headerTrailing: MyPushButton {
                    text: qsTr("Tune")
                    kind: "ghost"
                    iconName: "chevronRight"
                    onClicked: root.showTab("performance")
                }

                SettingRow {
                    divider: false
                    iconName: "wave"
                    label: qsTr("Refresh rate")
                    MyText {
                        text: PerformanceTabController.refreshRate > 0
                              ? Math.round(PerformanceTabController.refreshRate) + " Hz" : "–"
                        color: Theme.textStrong
                        font.weight: Font.DemiBold
                    }
                }
                SettingRow {
                    iconName: "resolution"
                    label: qsTr("Render resolution")
                    description: qsTr("Per eye, as requested from applications")
                    MyText {
                        text: PerformanceTabController.renderWidth > 0
                              ? PerformanceTabController.renderWidth + " × " + PerformanceTabController.renderHeight : "–"
                        color: Theme.textStrong
                        font.weight: Font.DemiBold
                        font.features: { "tnum": 1 }
                    }
                }
                SettingRow {
                    iconName: "monitor"
                    label: qsTr("Supersampling")
                    description: VideoTabController.allowSupersampleOverride
                                 ? qsTr("Manual override") : qsTr("Automatic (SteamVR)")
                    MyText {
                        text: VideoTabController.allowSupersampleOverride
                              ? Math.round(VideoTabController.superSampling * 100) + "%" : qsTr("Auto")
                        color: Theme.textStrong
                        font.weight: Font.DemiBold
                    }
                }
                SettingRow {
                    iconName: "sparkle"
                    label: qsTr("Motion smoothing")
                    description: PerformanceTabController.motionSmoothingSupported
                                 ? "" : qsTr("Not supported by this headset or GPU")
                    StatusPill {
                        compact: true
                        status: !PerformanceTabController.motionSmoothingSupported ? "off"
                              : PerformanceTabController.motionSmoothingActive ? "ok" : "off"
                        text: !PerformanceTabController.motionSmoothingSupported ? qsTr("Unavailable")
                            : PerformanceTabController.motionSmoothingActive ? qsTr("Active")
                            : VideoTabController.motionSmoothing ? qsTr("Standby") : qsTr("Off")
                    }
                }
            }

            // ------------------------------------------------ devices
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Devices")
                subtitle: qsTr("%1 controller(s), %2 tracker(s), %3 base station(s)")
                          .arg(DiagnosticsTabController.controllerCount)
                          .arg(DiagnosticsTabController.trackerCount)
                          .arg(DiagnosticsTabController.baseStationCount)
                iconName: "controllers"
                active: DiagnosticsTabController.controllerCount > 0

                headerTrailing: MyPushButton {
                    text: qsTr("Details")
                    kind: "ghost"
                    iconName: "chevronRight"
                    onClicked: root.showTab("diagnostics", 1)
                }

                Repeater {
                    model: DiagnosticsTabController.devices.filter(function(d) {
                        return d.type !== "basestation" && d.type !== "other"
                    }).slice(0, 6)
                    delegate: SettingRow {
                        required property var modelData
                        required property int index
                        divider: index > 0
                        iconName: modelData.type === "hmd" ? "headset"
                                : modelData.type === "tracker" ? "tracker" : "controller"
                        label: modelData.name
                        description: modelData.connected
                                     ? (modelData.tracking === "ok" ? qsTr("Tracking")
                                        : modelData.tracking === "outOfRange" ? qsTr("Out of range")
                                        : modelData.tracking === "calibrating" ? qsTr("Calibrating")
                                        : modelData.tracking === "rotationOnly" ? qsTr("Rotation only")
                                        : qsTr("Not tracking"))
                                     : qsTr("Disconnected")
                        BatteryIndicator {
                            visible: modelData.battery >= 0
                            level: modelData.battery
                            charging: modelData.charging
                        }
                        StatusPill {
                            compact: true
                            status: !modelData.connected ? "error"
                                  : modelData.tracking === "ok" ? "ok" : "warn"
                            text: !modelData.connected ? qsTr("Offline")
                                : modelData.tracking === "ok" ? qsTr("OK") : qsTr("Check")
                        }
                    }
                }

                Text {
                    visible: DiagnosticsTabController.devices.length === 0
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    text: DiagnosticsTabController.steamVRConnected
                          ? qsTr("No tracked devices reported yet.")
                          : qsTr("Start SteamVR to see your devices.")
                    color: Theme.textMuted
                    font.pointSize: Theme.fontBody - 1
                    wrapMode: Text.WordWrap
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            // ------------------------------------------------ health
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("System health")
                subtitle: DiagnosticsTabController.runtimeVersion.length > 0
                          ? qsTr("SteamVR %1").arg(DiagnosticsTabController.runtimeVersion)
                          : qsTr("SteamVR runtime")
                iconName: "shield"
                active: DiagnosticsTabController.healthLevel === 0

                Repeater {
                    model: DiagnosticsTabController.issues.slice(0, 3)
                    delegate: SettingRow {
                        required property var modelData
                        required property int index
                        divider: index > 0
                        iconName: modelData.severity >= 2 ? "error" : modelData.severity === 1 ? "alert" : "info"
                        label: modelData.title
                        description: modelData.detail
                    }
                }
                Banner {
                    visible: DiagnosticsTabController.issues.length === 0
                    tone: "ok"
                    title: qsTr("No problems detected")
                    text: qsTr("Configuration checks passed and all devices respond.")
                }
                MyPushButton {
                    Layout.topMargin: 8
                    text: qsTr("Open diagnostics")
                    kind: "ghost"
                    iconName: "diagnostics"
                    onClicked: root.showTab("diagnostics", 0)
                }
            }

            // ------------------------------------------------ profiles
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Quick profiles")
                subtitle: qsTr("Apply a complete configuration in one click")
                iconName: "profiles"

                Flow {
                    Layout.fillWidth: true
                    spacing: 10
                    Repeater {
                        model: ProfilesTabController.profiles
                        delegate: Chip {
                            required property var modelData
                            text: modelData.name
                            selected: modelData.id === ProfilesTabController.activeProfileId
                            iconName: modelData.category === "gaming" ? "controllers"
                                    : modelData.category === "simulation" ? "monitor"
                                    : modelData.category === "social" ? "globe"
                                    : modelData.category === "general" ? "sparkle" : "profiles"
                            onClicked: ProfilesTabController.applyProfile(modelData.id)
                        }
                    }
                }
                MyPushButton {
                    Layout.topMargin: 12
                    text: qsTr("Manage profiles")
                    kind: "ghost"
                    iconName: "chevronRight"
                    onClicked: root.showTab("profiles")
                }
            }
        }
    }

    // Original home page: video/chaperone profile shortcuts, stats, microphone.
    RootPage {
        stackView: mainView
        embedded: true
    }
}
