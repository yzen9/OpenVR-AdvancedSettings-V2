import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import ".."

// VR performance: presets, live frame timing, rendering and refresh rate.
// Controls only appear for settings SteamVR really exposes on this system.
TabPage {
    id: perf
    title: qsTr("Performance")
    subtitle: PerformanceTabController.gpuName.length > 0
              ? qsTr("Rendering on %1").arg(PerformanceTabController.gpuName)
              : qsTr("Frame timing, resolution and refresh rate")
    tabs: [qsTr("Optimization"), qsTr("Session statistics")]

    headerTrailing: [
        StatusPill {
            status: PerformanceTabController.performanceState === 3 ? "error"
                  : PerformanceTabController.performanceState === 2 ? "warn"
                  : PerformanceTabController.performanceState === 1 ? "ok" : "off"
            text: PerformanceTabController.performanceState === 3 ? qsTr("Over budget")
                : PerformanceTabController.performanceState === 2 ? qsTr("Tight")
                : PerformanceTabController.performanceState === 1 ? qsTr("Smooth")
                : qsTr("Idle")
        }
    ]

    function fmt(v, d) { return (v === undefined || isNaN(v)) ? "–" : Number(v).toFixed(d) }

    readonly property var presets: [
        { id: "auto", name: qsTr("Automatic"), icon: "sparkle",
          text: qsTr("SteamVR picks the resolution for your GPU.") },
        { id: "performance", name: qsTr("Performance"), icon: "performance",
          text: qsTr("80% resolution, motion smoothing on. Maximum frame rate.") },
        { id: "balanced", name: qsTr("Balanced"), icon: "contrast",
          text: qsTr("Native 100% resolution, motion smoothing on.") },
        { id: "quality", name: qsTr("Visual Quality"), icon: "eye",
          text: qsTr("150% resolution with filtering. Needs GPU headroom.") }
    ]

    // SteamVR recomputes the recommended size shortly after a change.
    Timer {
        id: displayRefresh
        interval: 900
        onTriggered: PerformanceTabController.refreshDisplayInfo()
    }

    ScrollPage {
        // ------------------------------------------------ optimization
        Card {
            title: qsTr("Optimization profile")
            subtitle: qsTr("Presets only change SteamVR's own rendering settings and can be undone at any time.")
            iconName: "sparkle"
            active: PerformanceTabController.activePreset.length > 0

            GridLayout {
                Layout.fillWidth: true
                columns: 4
                columnSpacing: 12
                rowSpacing: 12

                Repeater {
                    model: perf.presets
                    delegate: Button {
                        id: presetButton
                        required property var modelData
                        readonly property bool selected: PerformanceTabController.activePreset === modelData.id
                        readonly property bool recommended: PerformanceTabController.recommendedPreset === modelData.id
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: presetColumn.implicitHeight + 32
                        hoverEnabled: true
                        padding: 16
                        background: Rectangle {
                            radius: Theme.radius
                            color: presetButton.selected ? Theme.accentSoft
                                 : (presetButton.hovered || presetButton.activeFocus) ? Theme.controlHover : Theme.surfaceAlt
                            border.width: presetButton.selected ? 2 : 1
                            border.color: presetButton.selected ? Theme.accent : Theme.cardBorder
                            Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                        }
                        contentItem: ColumnLayout {
                            id: presetColumn
                            spacing: 8
                            RowLayout {
                                Layout.fillWidth: true
                                Icon {
                                    name: presetButton.modelData.icon
                                    color: presetButton.selected ? Theme.accent : Theme.textSecondary
                                    size: 24
                                }
                                Item { Layout.fillWidth: true }
                                Icon {
                                    visible: presetButton.selected
                                    name: "success"
                                    color: Theme.accent
                                    size: 22
                                }
                            }
                            Text {
                                Layout.fillWidth: true
                                text: presetButton.modelData.name
                                color: Theme.textStrong
                                font.pointSize: Theme.fontBody
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                            Text {
                                Layout.fillWidth: true
                                text: presetButton.modelData.text
                                color: Theme.textMuted
                                font.pointSize: Theme.fontCaption
                                wrapMode: Text.WordWrap
                                maximumLineCount: 3
                            }
                            StatusPill {
                                visible: presetButton.recommended && !presetButton.selected
                                compact: true
                                status: "info"
                                text: qsTr("Recommended")
                            }
                        }
                        onClicked: {
                            OverlayController.playActivationSound()
                            if (PerformanceTabController.applyPreset(modelData.id)) {
                                root.toast(qsTr("%1 preset applied").arg(modelData.name), 1)
                                displayRefresh.restart()
                            }
                        }
                    }
                }
            }

            Banner {
                Layout.topMargin: 6
                tone: PerformanceTabController.performanceState === 3 ? "error"
                    : PerformanceTabController.performanceState === 2 ? "warn" : "accent"
                title: qsTr("Recommendation")
                text: PerformanceTabController.recommendation
                MyPushButton {
                    visible: PerformanceTabController.recommendedPreset.length > 0
                             && PerformanceTabController.recommendedPreset !== PerformanceTabController.activePreset
                    text: qsTr("Apply")
                    kind: "primary"
                    onClicked: {
                        if (PerformanceTabController.applyPreset(PerformanceTabController.recommendedPreset)) {
                            root.toast(qsTr("Recommended preset applied"), 1)
                            displayRefresh.restart()
                        }
                    }
                }
            }
        }

        // ------------------------------------------------ frame timing
        Card {
            title: qsTr("Frame timing")
            subtitle: PerformanceTabController.statsAvailable
                      ? qsTr("Averaged over the last half second, measured by the SteamVR compositor")
                      : qsTr("No VR application is rendering right now")
            iconName: "clock"
            active: PerformanceTabController.statsAvailable
            headerTrailing: MyPushButton {
                text: qsTr("Reset counters")
                kind: "ghost"
                iconName: "refresh"
                onClicked: PerformanceTabController.resetSessionCounters()
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 4
                columnSpacing: 12
                rowSpacing: 12
                Repeater {
                    model: [
                        { label: qsTr("Application"), value: PerformanceTabController.statsAvailable ? perf.fmt(PerformanceTabController.appFps, 1) : "–", unit: qsTr("fps") },
                        { label: qsTr("Compositor"), value: PerformanceTabController.statsAvailable ? perf.fmt(PerformanceTabController.compositorFps, 1) : "–", unit: qsTr("fps") },
                        { label: qsTr("Dropped (session)"), value: String(PerformanceTabController.droppedFramesSession), unit: "" },
                        { label: qsTr("Reprojected (session)"), value: String(PerformanceTabController.reprojectedFramesSession), unit: "" }
                    ]
                    delegate: Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: 76
                        radius: Theme.radiusSmall + 2
                        color: Theme.surfaceAlt
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 14
                            spacing: 2
                            Text {
                                text: modelData.label
                                color: Theme.textMuted
                                font.pointSize: Theme.fontCaption
                            }
                            RowLayout {
                                spacing: 5
                                Text {
                                    text: modelData.value
                                    color: Theme.textStrong
                                    font.pointSize: Theme.fontTitle
                                    font.weight: Font.DemiBold
                                    font.features: { "tnum": 1 }
                                }
                                Text {
                                    text: modelData.unit
                                    color: Theme.textMuted
                                    font.pointSize: Theme.fontCaption
                                }
                            }
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 10
                spacing: 18
                Repeater {
                    model: [
                        { name: qsTr("GPU %1 ms").arg(perf.fmt(PerformanceTabController.appGpuMs, 1)), color: Theme.accent },
                        { name: qsTr("CPU %1 ms").arg(perf.fmt(PerformanceTabController.appCpuMs, 1)), color: Theme.textMuted },
                        { name: qsTr("Budget %1 ms").arg(perf.fmt(PerformanceTabController.frameBudgetMs, 1)), color: Theme.warning }
                    ]
                    delegate: RowLayout {
                        required property var modelData
                        spacing: 8
                        Rectangle { Layout.preferredWidth: 14; Layout.preferredHeight: 4; radius: 2; color: modelData.color }
                        Text { text: modelData.name; color: Theme.textSecondary; font.pointSize: Theme.fontCaption + 1 }
                    }
                }
                Item { Layout.fillWidth: true }
                Text {
                    text: qsTr("Compositor GPU %1 ms").arg(perf.fmt(PerformanceTabController.compositorGpuMs, 1))
                    color: Theme.textMuted
                    font.pointSize: Theme.fontCaption
                }
            }

            Sparkline {
                Layout.fillWidth: true
                Layout.preferredHeight: 130
                Layout.topMargin: 6
                visible: PerformanceTabController.gpuHistory.length > 1
                series: PerformanceTabController.gpuHistory
                secondary: PerformanceTabController.cpuHistory
                budget: PerformanceTabController.frameBudgetMs
                capacity: 90
            }
            Text {
                visible: PerformanceTabController.gpuHistory.length <= 1
                Layout.fillWidth: true
                Layout.topMargin: 6
                text: qsTr("The graph fills in while a VR application renders.")
                color: Theme.textMuted
                font.pointSize: Theme.fontCaption + 1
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
                title: qsTr("Rendering")
                subtitle: PerformanceTabController.renderWidth > 0
                          ? qsTr("Per eye: %1 × %2").arg(PerformanceTabController.renderWidth).arg(PerformanceTabController.renderHeight)
                          : ""
                iconName: "resolution"
                active: VideoTabController.allowSupersampleOverride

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
                SettingRow {
                    label: qsTr("Render resolution")
                    description: qsTr("Supersampling, %1 of the headset's native resolution").arg(Math.round(ssSlider.value * 100) + "%")
                    dimmed: !VideoTabController.allowSupersampleOverride
                    MyText {
                        text: Math.round(ssSlider.value * 100) + "%"
                        color: Theme.textStrong
                        font.weight: Font.DemiBold
                        Layout.preferredWidth: 60
                        horizontalAlignment: Text.AlignRight
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    MyPushButton {
                        text: "−"
                        Layout.preferredWidth: Theme.controlHeight
                        enabled: VideoTabController.allowSupersampleOverride
                        onClicked: { ssSlider.value = Math.max(ssSlider.from, ssSlider.value - 0.1); ssSlider.commit() }
                    }
                    MySlider {
                        id: ssSlider
                        Layout.fillWidth: true
                        from: 0.2
                        to: 3.0
                        stepSize: 0.05
                        enabled: VideoTabController.allowSupersampleOverride
                        value: VideoTabController.superSampling
                        function commit() {
                            if (Math.abs(value - VideoTabController.superSampling) > 0.001) {
                                VideoTabController.superSampling = value
                                displayRefresh.restart()
                            }
                        }
                        // Applied on release: SteamVR writes its settings file on every change.
                        onPressedChanged: if (!pressed) commit()
                        Connections {
                            target: VideoTabController
                            function onSuperSamplingChanged() { if (!ssSlider.pressed) ssSlider.value = VideoTabController.superSampling }
                        }
                    }
                    MyPushButton {
                        text: "+"
                        Layout.preferredWidth: Theme.controlHeight
                        enabled: VideoTabController.allowSupersampleOverride
                        onClicked: { ssSlider.value = Math.min(ssSlider.to, ssSlider.value + 0.1); ssSlider.commit() }
                    }
                }
                SettingRow {
                    label: qsTr("Advanced supersample filtering")
                    description: qsTr("Sharper downsampling when rendering above 100%")
                    Toggle {
                        value: VideoTabController.allowSupersampleFiltering
                        onUserToggled: function(on) { VideoTabController.allowSupersampleFiltering = on }
                    }
                }
                SettingRow {
                    visible: PerformanceTabController.motionSmoothingSupported
                    label: qsTr("Motion smoothing")
                    description: PerformanceTabController.motionSmoothingActive
                                 ? qsTr("Active now: synthesizing frames the application misses")
                                 : qsTr("Synthesizes frames when the application can't keep up")
                    Toggle {
                        value: VideoTabController.motionSmoothing
                        onUserToggled: function(on) { VideoTabController.motionSmoothing = on }
                    }
                }
                Text {
                    visible: !PerformanceTabController.motionSmoothingSupported
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    text: qsTr("Motion smoothing isn't supported by this headset or GPU, so its control is hidden.")
                    color: Theme.textMuted
                    font.pointSize: Theme.fontCaption
                    wrapMode: Text.WordWrap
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
                iconName: "wave"
                active: PerformanceTabController.refreshRateSelectable

                Text {
                    Layout.fillWidth: true
                    visible: PerformanceTabController.refreshRateSelectable
                    text: qsTr("Rates offered by this headset. Higher is smoother but shrinks the frame budget.")
                    color: Theme.textMuted
                    font.pointSize: Theme.fontCaption + 0.5
                    wrapMode: Text.WordWrap
                }
                Flow {
                    Layout.fillWidth: true
                    Layout.topMargin: 12
                    spacing: 10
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
                SettingRow {
                    Layout.topMargin: 8
                    visible: PerformanceTabController.refreshRateSelectable
                    label: qsTr("Frame budget")
                    description: qsTr("Time each frame may take at the current rate")
                    MyText {
                        text: perf.fmt(PerformanceTabController.frameBudgetMs, 2) + " ms"
                        color: Theme.textStrong
                        font.weight: Font.DemiBold
                    }
                }
                Banner {
                    visible: !PerformanceTabController.refreshRateSelectable
                    tone: "info"
                    title: qsTr("Fixed refresh rate")
                    text: qsTr("This headset doesn't expose selectable refresh rates through OpenVR. Use the headset vendor's software to change it.")
                }
                Banner {
                    visible: PerformanceTabController.refreshRateSelectable
                             && PerformanceTabController.preferredRefreshRate > 0
                             && Math.abs(PerformanceTabController.preferredRefreshRate - PerformanceTabController.refreshRate) > 0.5
                    Layout.topMargin: 8
                    tone: "warn"
                    title: qsTr("Change pending")
                    text: qsTr("Some headsets switch only after SteamVR restarts.")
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
}
