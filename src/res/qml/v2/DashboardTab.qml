import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import ".."
import "hardware.js" as Hardware

// Overview of the VR session: live frame timing, the headset, tracked
// devices, configuration health and the global profiles. Every value comes
// from OpenVR; what the runtime doesn't report is shown as such.
TabPage {
    id: dashboard
    title: qsTr("Dashboard")
    subtitle: PerformanceTabController.sceneApplication.length > 0
              ? qsTr("Running: %1").arg(PerformanceTabController.sceneApplication)
              : qsTr("No VR application running")
    tabs: [qsTr("Overview"), qsTr("Quick actions")]

    function fmt(v, digits) {
        return (v === undefined || isNaN(v)) ? "–" : Number(v).toFixed(digits)
    }

    function loadStatus(ms) {
        var budget = PerformanceTabController.frameBudgetMs
        if (!PerformanceTabController.statsAvailable || budget <= 0) return ""
        return ms > budget ? "error" : ms > budget * 0.85 ? "warn" : ""
    }

    readonly property bool live: PerformanceTabController.statsAvailable

    ScrollPage {
        // ---------------------------------------------- live frame timing
        Card {
            title: qsTr("Frame timing")
            subtitle: dashboard.live
                      ? qsTr("Last half second, from the SteamVR compositor")
                      : qsTr("Readings appear while a VR application is rendering")
            headerTrailing: MyPushButton {
                text: qsTr("Performance")
                kind: "link"
                iconName: "chevronRight"
                onClicked: root.showTab("performance")
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                spacing: 0

                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("Application frame rate")
                    available: dashboard.live
                    value: dashboard.fmt(PerformanceTabController.appFps, 0)
                    unit: qsTr("fps")
                    note: PerformanceTabController.refreshRate > 0
                          ? qsTr("Headset runs at %1 Hz").arg(Math.round(PerformanceTabController.refreshRate)) : ""
                }
                Rectangle { Layout.fillHeight: true; Layout.preferredWidth: 1; Layout.leftMargin: 20; Layout.rightMargin: 20; color: Theme.divider }
                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("GPU frame time")
                    available: dashboard.live
                    value: dashboard.fmt(PerformanceTabController.appGpuMs, 1)
                    unit: "ms"
                    status: dashboard.loadStatus(PerformanceTabController.appGpuMs)
                    ratio: PerformanceTabController.frameBudgetMs > 0
                           ? PerformanceTabController.appGpuMs / PerformanceTabController.frameBudgetMs : -1
                    note: PerformanceTabController.frameBudgetMs > 0
                          ? qsTr("of %1 ms budget").arg(dashboard.fmt(PerformanceTabController.frameBudgetMs, 1)) : ""
                }
                Rectangle { Layout.fillHeight: true; Layout.preferredWidth: 1; Layout.leftMargin: 20; Layout.rightMargin: 20; color: Theme.divider }
                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("CPU frame time")
                    available: dashboard.live
                    value: dashboard.fmt(PerformanceTabController.appCpuMs, 1)
                    unit: "ms"
                    status: dashboard.loadStatus(PerformanceTabController.appCpuMs)
                    ratio: PerformanceTabController.frameBudgetMs > 0
                           ? PerformanceTabController.appCpuMs / PerformanceTabController.frameBudgetMs : -1
                    note: PerformanceTabController.frameBudgetMs > 0
                          ? qsTr("of %1 ms budget").arg(dashboard.fmt(PerformanceTabController.frameBudgetMs, 1)) : ""
                }
                Rectangle { Layout.fillHeight: true; Layout.preferredWidth: 1; Layout.leftMargin: 20; Layout.rightMargin: 20; color: Theme.divider }
                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("Reprojected frames")
                    available: dashboard.live
                    value: dashboard.fmt(PerformanceTabController.reprojectionRatio * 100, 1)
                    unit: "%"
                    status: !dashboard.live ? ""
                          : PerformanceTabController.reprojectionRatio > 0.15 ? "error"
                          : PerformanceTabController.reprojectionRatio > 0.03 ? "warn" : ""
                    note: PerformanceTabController.droppedFramesSession === 1 ? qsTr("1 dropped this session")
                          : qsTr("%1 dropped this session").arg(PerformanceTabController.droppedFramesSession)
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            // ------------------------------------------------ headset
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Headset")

                RowLayout {
                    Layout.fillWidth: true
                    Layout.bottomMargin: 6
                    spacing: 10
                    Icon {
                        name: Hardware.brandIcon(PerformanceTabController.hmdManufacturer)
                        size: 18
                        color: Theme.textSecondary
                    }
                    Text {
                        Layout.fillWidth: true
                        text: PerformanceTabController.hmdModel.length > 0
                              ? (PerformanceTabController.hmdManufacturer + " " + PerformanceTabController.hmdModel).trim()
                              : DiagnosticsTabController.steamVRConnected ? qsTr("No headset detected")
                                                                          : qsTr("SteamVR is not running")
                        color: Theme.textStrong
                        font.pointSize: Theme.fontBody
                        font.weight: Font.Medium
                        elide: Text.ElideRight
                    }
                }
                KeyValueRow {
                    label: qsTr("Refresh rate")
                    value: PerformanceTabController.refreshRate > 0
                           ? Math.round(PerformanceTabController.refreshRate) + " Hz" : qsTr("Not reported")
                }
                KeyValueRow {
                    label: qsTr("Render resolution per eye")
                    value: PerformanceTabController.renderWidth > 0
                           ? PerformanceTabController.renderWidth + " × " + PerformanceTabController.renderHeight
                           : qsTr("Not reported")
                }
                KeyValueRow {
                    label: qsTr("Resolution scale")
                    value: VideoTabController.allowSupersampleOverride
                           ? Math.round(VideoTabController.superSampling * 100) + " %"
                           : qsTr("Automatic")
                }
                KeyValueRow {
                    label: qsTr("Motion smoothing")
                    value: !PerformanceTabController.motionSmoothingSupported ? qsTr("Not supported")
                         : PerformanceTabController.motionSmoothingActive ? qsTr("Active")
                         : VideoTabController.motionSmoothing ? qsTr("On, idle") : qsTr("Off")
                    valueColor: PerformanceTabController.motionSmoothingSupported ? Theme.textStrong : Theme.textMuted
                }
            }

            // ------------------------------------------------ devices
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Tracked devices")
                headerTrailing: MyPushButton {
                    text: qsTr("Details")
                    kind: "link"
                    iconName: "chevronRight"
                    onClicked: root.showTab("diagnostics", 1)
                }

                Repeater {
                    model: DiagnosticsTabController.devices.filter(function(d) {
                        return d.type !== "basestation" && d.type !== "other"
                    }).slice(0, 6)
                    delegate: KeyValueRow {
                        required property var modelData
                        required property int index
                        divider: index > 0
                        label: modelData.name
                        value: Hardware.trackingText(modelData, qsTr)
                        valueColor: Hardware.needsAttention(modelData) ? Theme.warning : Theme.textSecondary
                        BatteryIndicator {
                            visible: modelData.battery >= 0
                            level: modelData.battery
                            charging: modelData.charging
                        }
                    }
                }
                KeyValueRow {
                    visible: DiagnosticsTabController.baseStationCount > 0
                    label: qsTr("Base stations")
                    value: DiagnosticsTabController.baseStationCount
                }
                Text {
                    visible: DiagnosticsTabController.devices.length === 0
                    Layout.fillWidth: true
                    text: DiagnosticsTabController.steamVRConnected
                          ? qsTr("SteamVR reports no tracked devices.")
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
                title: qsTr("Configuration checks")
                headerTrailing: MyPushButton {
                    text: qsTr("Diagnostics")
                    kind: "link"
                    iconName: "chevronRight"
                    onClicked: root.showTab("diagnostics", 0)
                }

                Repeater {
                    model: DiagnosticsTabController.issues.slice(0, 3)
                    delegate: SettingRow {
                        required property var modelData
                        required property int index
                        divider: index > 0
                        iconName: modelData.severity >= 2 ? "error" : modelData.severity === 1 ? "alert" : "info"
                        iconColor: modelData.severity >= 2 ? Theme.danger
                                 : modelData.severity === 1 ? Theme.warning : Theme.textSecondary
                        label: modelData.title
                        description: modelData.detail
                    }
                }
                Text {
                    visible: DiagnosticsTabController.issues.length === 0
                    Layout.fillWidth: true
                    text: qsTr("All checks passed.")
                    color: Theme.textSecondary
                    font.pointSize: Theme.fontBody - 1
                }
                Text {
                    visible: DiagnosticsTabController.issues.length > 3
                    Layout.fillWidth: true
                    Layout.topMargin: 6
                    text: qsTr("%1 more in Diagnostics").arg(DiagnosticsTabController.issues.length - 3)
                    color: Theme.textMuted
                    font.pointSize: Theme.fontCaption
                }
            }

            // ------------------------------------------------ profiles
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Profiles")
                subtitle: qsTr("Applies rendering, display, chaperone and locomotion settings at once")
                headerTrailing: MyPushButton {
                    text: qsTr("Manage")
                    kind: "link"
                    iconName: "chevronRight"
                    onClicked: root.showTab("profiles")
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: ProfilesTabController.profiles
                        delegate: Chip {
                            required property var modelData
                            text: modelData.name
                            selected: modelData.id === ProfilesTabController.activeProfileId
                            onClicked: ProfilesTabController.applyProfile(modelData.id)
                        }
                    }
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
