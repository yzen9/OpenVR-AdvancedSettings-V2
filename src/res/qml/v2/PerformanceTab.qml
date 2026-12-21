import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import ".."
import "hardware.js" as Hardware

// VR performance: live frame timing, rendering presets, resolution, motion
// smoothing and refresh rate. Controls only appear for settings SteamVR
// really exposes on this system.
TabPage {
    id: perf
    title: qsTr("Performance")
    subtitle: PerformanceTabController.gpuName.length > 0
              ? qsTr("Rendering on %1").arg(PerformanceTabController.gpuName)
              : qsTr("Frame timing, resolution and refresh rate")
    tabs: VRChatTabController.supported
          ? [qsTr("Optimization"), qsTr("Session statistics"), qsTr("VRChat PCVR")]
          : [qsTr("Optimization"), qsTr("Session statistics")]

    function fmt(v, d) { return (v === undefined || isNaN(v)) ? "–" : Number(v).toFixed(d) }

    function loadStatus(ms) {
        var budget = PerformanceTabController.frameBudgetMs
        if (!PerformanceTabController.statsAvailable || budget <= 0) return ""
        return ms > budget ? "error" : ms > budget * 0.85 ? "warn" : ""
    }

    readonly property bool live: PerformanceTabController.statsAvailable

    readonly property var presets: [
        { id: "auto", name: qsTr("Automatic"),
          text: qsTr("SteamVR picks the render resolution for your GPU.") },
        { id: "performance", name: qsTr("Performance"),
          text: qsTr("80 % resolution, motion smoothing on, filtering off.") },
        { id: "balanced", name: qsTr("Balanced"),
          text: qsTr("100 % resolution, motion smoothing and filtering on.") },
        { id: "quality", name: qsTr("Visual quality"),
          text: qsTr("150 % resolution with filtering. Needs GPU headroom.") }
    ]

    // SteamVR recomputes the recommended size shortly after a change.
    Timer {
        id: displayRefresh
        interval: 900
        onTriggered: PerformanceTabController.refreshDisplayInfo()
    }

    ScrollPage {
        // ------------------------------------------------ frame timing
        Card {
            title: qsTr("Frame timing")
            subtitle: perf.live
                      ? qsTr("Averaged over the last half second, measured by the SteamVR compositor")
                      : qsTr("No VR application is rendering. Readings appear when one starts.")
            headerTrailing: MyPushButton {
                text: qsTr("Reset counters")
                kind: "ghost"
                onClicked: PerformanceTabController.resetSessionCounters()
            }

            GridLayout {
                Layout.fillWidth: true
                Layout.topMargin: 4
                columns: 6
                columnSpacing: 24
                rowSpacing: 12
                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("Application")
                    available: perf.live
                    value: perf.fmt(PerformanceTabController.appFps, 1)
                    unit: qsTr("fps")
                }
                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("Compositor")
                    available: perf.live
                    value: perf.fmt(PerformanceTabController.compositorFps, 1)
                    unit: qsTr("fps")
                }
                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("GPU frame time")
                    available: perf.live
                    value: perf.fmt(PerformanceTabController.appGpuMs, 1)
                    unit: "ms"
                    status: perf.loadStatus(PerformanceTabController.appGpuMs)
                }
                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("CPU frame time")
                    available: perf.live
                    value: perf.fmt(PerformanceTabController.appCpuMs, 1)
                    unit: "ms"
                    status: perf.loadStatus(PerformanceTabController.appCpuMs)
                }
                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("Dropped frames")
                    value: String(PerformanceTabController.droppedFramesSession)
                    note: qsTr("This session")
                }
                StatTile {
                    Layout.preferredWidth: 1
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("Reprojected")
                    value: String(PerformanceTabController.reprojectedFramesSession)
                    note: qsTr("This session")
                }
            }

            // Legend
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 18
                spacing: 20
                Repeater {
                    model: [
                        { name: qsTr("Application GPU"), color: Theme.accent, dashed: false },
                        { name: qsTr("Application CPU"), color: Theme.textSecondary, dashed: false },
                        { name: qsTr("Frame budget %1 ms").arg(perf.fmt(PerformanceTabController.frameBudgetMs, 1)), color: Theme.warning, dashed: true }
                    ]
                    delegate: RowLayout {
                        id: legendEntry
                        required property var modelData
                        spacing: 8
                        Row {
                            spacing: 2
                            Repeater {
                                model: legendEntry.modelData.dashed ? 3 : 1
                                Rectangle {
                                    width: legendEntry.modelData.dashed ? 4 : 16
                                    height: 2
                                    color: legendEntry.modelData.color
                                }
                            }
                        }
                        Text { text: legendEntry.modelData.name; color: Theme.textSecondary; font.pointSize: Theme.fontCaption }
                    }
                }
                Item { Layout.fillWidth: true }
                Text {
                    visible: perf.live
                    text: qsTr("Compositor GPU %1 ms").arg(perf.fmt(PerformanceTabController.compositorGpuMs, 1))
                    color: Theme.textMuted
                    font.pointSize: Theme.fontCaption
                }
            }

            Sparkline {
                Layout.fillWidth: true
                Layout.preferredHeight: 160
                Layout.topMargin: 8
                visible: PerformanceTabController.gpuHistory.length > 1
                series: PerformanceTabController.gpuHistory
                secondary: PerformanceTabController.cpuHistory
                budget: PerformanceTabController.frameBudgetMs
                capacity: 90
                spanSeconds: 45
            }
            Text {
                visible: PerformanceTabController.gpuHistory.length <= 1
                Layout.fillWidth: true
                Layout.topMargin: 8
                text: qsTr("The frame time history is recorded while a VR application renders and this panel is open.")
                color: Theme.textMuted
                font.pointSize: Theme.fontCaption
                wrapMode: Text.WordWrap
            }
        }

        // ------------------------------------------------ presets
        Card {
            title: qsTr("Rendering preset")
            subtitle: qsTr("Presets only change SteamVR's own rendering settings and can be changed back at any time.")

            ButtonGroup { id: presetGroup }
            Repeater {
                model: perf.presets
                delegate: Button {
                    id: presetRow
                    required property var modelData
                    required property int index
                    readonly property bool selected: PerformanceTabController.activePreset === modelData.id
                    readonly property bool suggested: PerformanceTabController.recommendedPreset === modelData.id
                    Layout.fillWidth: true
                    implicitHeight: Math.max(Theme.rowHeight, presetLine.implicitHeight + 16)
                    hoverEnabled: true
                    padding: 0
                    background: Rectangle {
                        color: presetRow.hovered ? Theme.hover : "transparent"
                        radius: Theme.radiusSmall
                        border.width: presetRow.visualFocus ? 2 : 0
                        border.color: Theme.accent
                        Rectangle {
                            visible: presetRow.index > 0
                            width: parent.width
                            height: 1
                            color: Theme.divider
                        }
                    }
                    contentItem: RowLayout {
                        id: presetLine
                        spacing: 14
                        // Radio mark
                        Rectangle {
                            Layout.leftMargin: 8
                            Layout.preferredWidth: 18
                            Layout.preferredHeight: 18
                            radius: 9
                            color: "transparent"
                            border.width: presetRow.selected ? 5 : 1.5
                            border.color: presetRow.selected ? Theme.accent : Theme.textMuted
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Text {
                                text: presetRow.modelData.name
                                color: Theme.textStrong
                                font.pointSize: Theme.fontBody
                                font.weight: presetRow.selected ? Font.DemiBold : Font.Normal
                            }
                            Text {
                                Layout.fillWidth: true
                                text: presetRow.modelData.text
                                color: Theme.textMuted
                                font.pointSize: Theme.fontCaption
                                wrapMode: Text.WordWrap
                            }
                        }
                        Text {
                            visible: presetRow.suggested && !presetRow.selected
                            Layout.rightMargin: 8
                            text: qsTr("Suggested for this session")
                            color: Theme.accent
                            font.pointSize: Theme.fontCaption
                            font.weight: Font.Medium
                        }
                    }
                    onClicked: {
                        if (selected) return
                        OverlayController.playActivationSound()
                        if (PerformanceTabController.applyPreset(modelData.id)) {
                            root.toast(qsTr("%1 preset applied").arg(modelData.name), 1)
                            displayRefresh.restart()
                        }
                    }
                }
            }

            Banner {
                Layout.topMargin: 12
                tone: PerformanceTabController.performanceState === 3 ? "error"
                    : PerformanceTabController.performanceState === 2 ? "warn" : "info"
                title: qsTr("Assessment")
                text: PerformanceTabController.recommendation
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            // ------------------------------------------------ rendering
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Resolution and smoothing")
                subtitle: PerformanceTabController.renderWidth > 0
                          ? qsTr("Applications render %1 × %2 per eye").arg(PerformanceTabController.renderWidth).arg(PerformanceTabController.renderHeight)
                          : qsTr("Render size not reported")

                SettingRow {
                    divider: false
                    label: qsTr("Manual resolution")
                    description: qsTr("Override SteamVR's automatic render resolution")
                    details: qsTr("Off: SteamVR chooses a resolution from a GPU benchmark. On: the value below is used for every application, multiplied by any per-application setting made in SteamVR.")
                    Toggle {
                        value: VideoTabController.allowSupersampleOverride
                        onUserToggled: function(on) {
                            VideoTabController.allowSupersampleOverride = on
                            displayRefresh.restart()
                        }
                    }
                }
                SliderRow {
                    enabled: VideoTabController.allowSupersampleOverride
                    label: qsTr("Render resolution")
                    description: VideoTabController.allowSupersampleOverride
                                 ? qsTr("Percentage of the headset's recommended resolution")
                                 : qsTr("Turn on manual resolution to change it")
                    from: 0.2
                    to: 3.0
                    stepSize: 0.05
                    buttonStep: 0.1
                    value: VideoTabController.superSampling
                    format: function(v) { return Math.round(v * 100) + " %" }
                    onCommitted: function(v) {
                        VideoTabController.superSampling = v
                        displayRefresh.restart()
                    }
                }
                SettingRow {
                    visible: PerformanceTabController.motionSmoothingSupported
                    label: qsTr("Motion smoothing")
                    description: PerformanceTabController.motionSmoothingActive
                                 ? qsTr("Active: synthesizing frames the application misses")
                                 : qsTr("Synthesizes frames when the application can't keep up")
                    Toggle {
                        value: VideoTabController.motionSmoothing
                        onUserToggled: function(on) { VideoTabController.motionSmoothing = on }
                    }
                }
                SettingRow {
                    visible: !PerformanceTabController.motionSmoothingSupported
                    label: qsTr("Motion smoothing")
                    description: qsTr("Not supported by this headset or GPU")
                    enabled: false
                }
                Disclosure {
                    title: qsTr("Advanced")
                    summary: VideoTabController.allowSupersampleFiltering
                             ? qsTr("Supersample filtering on") : qsTr("Supersample filtering off")
                    SettingRow {
                        divider: false
                        label: qsTr("Advanced supersample filtering")
                        description: qsTr("Sharper downsampling when rendering above 100 %")
                        Toggle {
                            value: VideoTabController.allowSupersampleFiltering
                            onUserToggled: function(on) { VideoTabController.allowSupersampleFiltering = on }
                        }
                    }
                }
            }

            // ------------------------------------------------ refresh rate
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Refresh rate")
                subtitle: PerformanceTabController.refreshRate > 0
                          ? qsTr("The headset runs at %1 Hz").arg(Math.round(PerformanceTabController.refreshRate))
                          : qsTr("Not reported by the headset")

                Flow {
                    Layout.fillWidth: true
                    spacing: 8
                    visible: PerformanceTabController.refreshRateSelectable
                    Repeater {
                        model: PerformanceTabController.availableRefreshRates
                        delegate: Chip {
                            required property var modelData
                            text: Math.round(modelData) + " Hz"
                            selected: Math.abs(modelData - (PerformanceTabController.preferredRefreshRate > 0
                                                            ? PerformanceTabController.preferredRefreshRate
                                                            : PerformanceTabController.refreshRate)) < 0.5
                            onClicked: {
                                if (PerformanceTabController.setPreferredRefreshRate(modelData)) {
                                    root.toast(qsTr("Refresh rate set to %1 Hz").arg(Math.round(modelData)), 1)
                                }
                            }
                        }
                    }
                }
                KeyValueRow {
                    Layout.topMargin: 10
                    visible: PerformanceTabController.refreshRate > 0
                    label: qsTr("Frame budget at this rate")
                    value: perf.fmt(PerformanceTabController.frameBudgetMs, 2) + " ms"
                }
                Text {
                    visible: !PerformanceTabController.refreshRateSelectable
                    Layout.fillWidth: true
                    text: qsTr("This headset doesn't offer selectable refresh rates through OpenVR. Use the headset vendor's software to change it.")
                    color: Theme.textMuted
                    font.pointSize: Theme.fontCaption
                    wrapMode: Text.WordWrap
                }
                Banner {
                    visible: PerformanceTabController.refreshRateSelectable
                             && PerformanceTabController.preferredRefreshRate > 0
                             && Math.abs(PerformanceTabController.preferredRefreshRate - PerformanceTabController.refreshRate) > 0.5
                    Layout.topMargin: 8
                    tone: "warn"
                    title: qsTr("Change pending")
                    text: qsTr("%1 Hz is requested. Some headsets switch only after SteamVR restarts.")
                          .arg(Math.round(PerformanceTabController.preferredRefreshRate))
                }
            }
        }
    }

    // Original statistics page: HMD distance, rotations, controller speed,
    // compositor counters with their reset buttons.
    StatisticsPage {
        stackView: mainView
        embedded: true
    }

    // System settings for VRChat with a streaming headset (Windows only).
    Loader {
        active: VRChatTabController.supported
        sourceComponent: VRChatPage {}
    }
}
