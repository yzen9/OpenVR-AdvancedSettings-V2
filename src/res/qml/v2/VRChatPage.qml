import QtQuick
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import ".."

// Performance > VRChat PCVR: Windows, NVIDIA, VRChat and SteamVR settings
// for VRChat on a streaming headset, with backup, check and restore.
ScrollPage {
    id: page

    readonly property bool busy: VRChatTabController.busy
    readonly property var allSettings: VRChatTabController.settings

    function settingsOf(block) {
        return allSettings.filter(function(s) { return s.block === block })
    }
    function countIn(block, status) {
        return settingsOf(block).filter(function(s) { return s.status === status }).length
    }
    function summary(block) {
        var list = settingsOf(block)
        var applicable = list.filter(function(s) { return s.status !== "notApplicable" }).length
        if (applicable === 0)
            return qsTr("Not applicable on this PC")
        return qsTr("%1 of %2 applied").arg(countIn(block, "applied")).arg(applicable)
    }
    function statusText(s) {
        if (s.waiting) return qsTr("Waiting for SteamVR")
        switch (s.status) {
        case "applied": return qsTr("Applied")
        case "notApplied": return qsTr("Not applied")
        case "notApplicable": return qsTr("Not applicable")
        default: return qsTr("Not verified")
        }
    }
    function statusTone(s) {
        if (s.waiting) return "warn"
        return s.status === "applied" ? "ok"
             : s.status === "notApplied" ? "warn"
             : s.status === "unverified" ? "error" : "off"
    }

    onVisibleChanged: if (visible) VRChatTabController.refresh(!VRChatTabController.ready)
    Component.onCompleted: if (visible) VRChatTabController.refresh(true)

    // Keeps the states current while the page is open.
    Timer {
        interval: 10000
        repeat: true
        running: page.visible && VRChatTabController.ready && !page.busy
        onTriggered: VRChatTabController.refresh(false)
    }

    // ------------------------------------------------------------ this PC
    Card {
        title: qsTr("This PC")
        subtitle: VRChatTabController.ready
                  ? qsTr("Read only. Nothing changes until you apply a setting.")
                  : qsTr("Checking this PC…")
        headerTrailing: MyPushButton {
            text: qsTr("Check again")
            iconName: "refresh"
            kind: "ghost"
            enabled: !page.busy
            onClicked: VRChatTabController.refresh(true)
        }

        Repeater {
            model: VRChatTabController.machine
            delegate: KeyValueRow {
                required property var modelData
                required property int index
                divider: index > 0
                label: modelData.label
                value: modelData.value
                valueColor: modelData.status === "warn" ? Theme.warning
                          : modelData.status === "off" ? Theme.textMuted : Theme.textStrong
            }
        }
    }

    Repeater {
        model: VRChatTabController.alerts
        delegate: Banner {
            required property var modelData
            tone: modelData.tone
            title: modelData.title
            text: modelData.text
        }
    }

    // ------------------------------------------------------------ actions
    Card {
        title: qsTr("Apply")
        subtitle: qsTr("Every change is saved first, read back after writing and can be undone with Restore.")

        SettingRow {
            divider: false
            label: qsTr("Preset")
            description: VRChatTabController.preset === 0
                         ? qsTr("Safe: power and Windows settings, NVIDIA profile, VRChat cache, SteamVR without the resolution.")
                         : qsTr("Max: everything on this page, including the render resolution, high priority and clearing the shader cache.")
            SegmentedControl {
                model: [qsTr("Safe"), qsTr("Max")]
                currentIndex: VRChatTabController.preset
                enabled: !page.busy
                onActivated: function(index) { VRChatTabController.preset = index }
            }
        }
        SettingRow {
            label: qsTr("Windows restore point")
            description: qsTr("Created before applying the preset. Windows allows one every 24 hours and needs System Protection turned on.")
            Toggle {
                value: VRChatTabController.restorePoint
                enabled: !page.busy
                onUserToggled: function(on) { VRChatTabController.restorePoint = on }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 12
            spacing: 10
            MyPushButton {
                text: qsTr("Apply preset")
                kind: "primary"
                iconName: "check"
                enabled: VRChatTabController.ready && !page.busy
                onClicked: VRChatTabController.applyPreset()
            }
            MyPushButton {
                text: qsTr("Simulate")
                iconName: "eye"
                enabled: VRChatTabController.ready && !page.busy
                onClicked: VRChatTabController.simulate()
            }
            MyPushButton {
                text: qsTr("Restore")
                iconName: "restore"
                enabled: VRChatTabController.canRestore && !page.busy
                onClicked: root.confirm(qsTr("Restore previous values?"),
                                        qsTr("Every setting changed on this page goes back to the value it had before. SteamVR settings wait until SteamVR is closed."),
                                        qsTr("Restore"), false,
                                        function() { VRChatTabController.restoreAll() })
            }
            Item { Layout.fillWidth: true }
            MyPushButton {
                text: qsTr("Backups")
                iconName: "archive"
                kind: "ghost"
                onClicked: VRChatTabController.openBackups()
            }
            MyPushButton {
                text: qsTr("Open log")
                iconName: "folder"
                kind: "ghost"
                onClicked: VRChatTabController.openLogs()
            }
        }

        ColumnLayout {
            visible: page.busy
            Layout.fillWidth: true
            Layout.topMargin: 14
            spacing: 6
            Text {
                Layout.fillWidth: true
                text: VRChatTabController.progressText.length > 0
                      ? VRChatTabController.progressText : qsTr("Working…")
                color: Theme.textSecondary
                font.pointSize: Theme.fontCaption + 0.5
                wrapMode: Text.WordWrap
            }
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 4
                radius: 2
                color: Theme.control
                Rectangle {
                    width: parent.width * Math.max(0.02, VRChatTabController.progress)
                    height: parent.height
                    radius: 2
                    color: Theme.accent
                    Behavior on width { NumberAnimation { duration: Theme.durationFast } }
                }
            }
        }
    }

    Banner {
        visible: VRChatTabController.steamVrPending.length > 0
        tone: "warn"
        title: qsTr("SteamVR has to be closed")
        text: VRChatTabController.steamVrPending === "restore"
              ? qsTr("SteamVR rewrites its settings file while it runs, so its previous values can only be put back once it is closed.")
              : qsTr("SteamVR rewrites its settings file while it runs, so these settings can only be written once it is closed. This overlay closes with it.")
        MyPushButton {
            text: qsTr("Close SteamVR and finish")
            enabled: !page.busy
            onClicked: root.confirm(qsTr("Close SteamVR?"),
                                    qsTr("SteamVR and this overlay close. The settings are written, checked and logged as soon as SteamVR has exited."),
                                    qsTr("Close SteamVR"), false,
                                    function() { VRChatTabController.finishWithSteamVrClosed() })
        }
    }
    Banner {
        visible: VRChatTabController.restartNeeded
        tone: "info"
        title: qsTr("Restart Windows")
        text: qsTr("GPU scheduling and power throttling take effect after a restart.")
    }

    // ------------------------------------------------------------ sections
    component SettingSection: Card {
        id: section
        property string block: ""
        property bool expanded: true
        default property alias extra: extraColumn.data
        subtitle: page.summary(block)
        headerTrailing: MyPushButton {
            text: section.expanded ? qsTr("Hide") : qsTr("Show")
            kind: "ghost"
            onClicked: section.expanded = !section.expanded
        }

        Repeater {
            model: section.expanded ? page.settingsOf(section.block) : []
            delegate: SettingRow {
                required property var modelData
                required property int index
                divider: index > 0
                label: modelData.title
                description: modelData.status === "notApplicable" || modelData.status === "unverified"
                             ? modelData.description + "\n" + modelData.message
                             : modelData.description + "\n"
                               + qsTr("Now: %1   Target: %2   Effect: %3")
                                 .arg(modelData.current).arg(modelData.target).arg(modelData.impact)
                details: modelData.details
                dimmed: modelData.status === "notApplicable"

                Text {
                    visible: modelData.risk === "moderate"
                    text: qsTr("Moderate")
                    color: Theme.warning
                    font.pointSize: Theme.fontCaption
                    font.weight: Font.Medium
                }
                StatusPill {
                    Layout.preferredWidth: Math.max(168, implicitWidth)
                    status: page.statusTone(modelData)
                    text: page.statusText(modelData)
                }
                Toggle {
                    value: modelData.status === "applied" || modelData.waiting
                    enabled: !page.busy && modelData.status !== "notApplicable"
                    onUserToggled: function(on) { VRChatTabController.setSettingEnabled(modelData.id, on) }
                }
            }
        }
        ColumnLayout {
            id: extraColumn
            visible: section.expanded && children.length > 0
            Layout.fillWidth: true
            spacing: 0
        }
    }

    component Note: Text {
        Layout.fillWidth: true
        Layout.topMargin: 6
        color: Theme.textSecondary
        font.pointSize: Theme.fontCaption + 0.5
        wrapMode: Text.WordWrap
    }

    component Checklist: ColumnLayout {
        property var items: []
        Layout.fillWidth: true
        spacing: 4
        Repeater {
            model: parent.items
            delegate: RowLayout {
                required property var modelData
                Layout.fillWidth: true
                spacing: 10
                Rectangle {
                    Layout.preferredWidth: 5
                    Layout.preferredHeight: 5
                    Layout.alignment: Qt.AlignTop
                    Layout.topMargin: 7
                    radius: 2.5
                    color: Theme.textMuted
                }
                Text {
                    Layout.fillWidth: true
                    text: modelData
                    color: Theme.text
                    font.pointSize: Theme.fontBody - 1
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    SettingSection {
        title: qsTr("Windows power and processor")
        block: "power"

        SettingRow {
            visible: VRChatTabController.nvidia
            label: qsTr("NVIDIA shader cache")
            description: qsTr("%1 MB. Only clear it after a driver update or when shaders look wrong: every game compiles its shaders again on its next start, which stutters at first.")
                         .arg(Math.round(VRChatTabController.shaderCacheMb))
            MyPushButton {
                text: qsTr("Clear")
                iconName: "trash"
                enabled: !page.busy
                onClicked: root.confirm(qsTr("Clear the shader cache?"),
                                        qsTr("Files in use are kept. The next start of VRChat takes longer and can stutter until its shaders are compiled again. This can't be undone, the cache simply rebuilds."),
                                        qsTr("Clear"), true,
                                        function() { VRChatTabController.clearShaderCache() })
            }
        }
    }

    SettingSection {
        title: qsTr("NVIDIA profile for VRChat")
        block: "nvidia"

        Note {
            text: qsTr("Only the profile of vrchat.exe is changed; other games and the global settings stay as they are. Antialiasing and anisotropic filtering are left to VRChat.")
        }
        Note {
            text: qsTr("Worth checking yourself in the NVIDIA app or Control Panel:")
        }
        Checklist {
            items: [qsTr("Image Sharpening: off"),
                    qsTr("DSR factors: off"),
                    qsTr("Shader cache size: unlimited"),
                    qsTr("Threaded optimization: auto")]
        }
    }

    SettingSection {
        title: "VRChat"
        block: "vrchat"

        SliderRow {
            label: qsTr("Cache size")
            description: qsTr("Up to %1 GB, the free space of its drive").arg(VRChatTabController.cacheSizeMax)
            from: 30
            to: Math.max(31, VRChatTabController.cacheSizeMax)
            stepSize: 5
            value: VRChatTabController.cacheSize
            enabled: !page.busy
            format: function(v) { return qsTr("%1 GB").arg(Math.round(v)) }
            onCommitted: function(v) { VRChatTabController.setCacheSize(Math.round(v)) }
        }
        SliderRow {
            label: qsTr("Keep downloads for")
            from: 30
            to: 180
            stepSize: 10
            value: VRChatTabController.cacheExpiry
            enabled: !page.busy
            format: function(v) { return qsTr("%1 days").arg(Math.round(v)) }
            onCommitted: function(v) { VRChatTabController.setCacheExpiry(Math.round(v)) }
        }
        Note {
            text: qsTr("Set these in VRChat itself, the module never writes its graphics settings:")
        }
        Checklist {
            items: [qsTr("Antialiasing: MSAA 4x, 8x if the graphics card has headroom"),
                    qsTr("Anisotropic filtering: Force enable"),
                    qsTr("Pixel light count: low"),
                    qsTr("Avatar culling, maximum shown: 10 to 24"),
                    qsTr("Hide avatars rated Poor and Very Poor"),
                    qsTr("Particle limiter: on"),
                    qsTr("Lower PhysBones limits"),
                    qsTr("Mirrors: off unless you need one")]
        }
        SettingRow {
            label: qsTr("Launch options")
            description: qsTr("Asks VRChat itself for high priority, which works even when Easy Anti-Cheat refuses the change from outside. Paste in Steam > VRChat > Properties > Launch options.")
            Text {
                text: "--process-priority=2"
                color: Theme.textStrong
                font.family: "monospace"
                font.pointSize: Theme.fontBody - 1
            }
            MyPushButton {
                text: qsTr("Copy")
                iconName: "copy"
                onClicked: VRChatTabController.copyText("--process-priority=2")
            }
        }
    }

    SettingSection {
        title: "SteamVR"
        block: "steamvr"

        SettingRow {
            label: qsTr("Render resolution")
            description: qsTr("Used by the fixed render resolution. Raise it only if you already hold your refresh rate.")
            Repeater {
                model: [100, 120, 140, 160]
                delegate: Chip {
                    required property int modelData
                    text: qsTr("%1 %").arg(modelData)
                    selected: VRChatTabController.renderScale === modelData
                    enabled: !page.busy
                    onClicked: VRChatTabController.setRenderScale(modelData)
                }
            }
        }
        Note {
            text: qsTr("SteamVR settings are only written while SteamVR is closed. Settings this SteamVR version doesn't have are marked Not applicable and never added.")
        }
    }

    Card {
        id: picoCard
        property bool expanded: false
        title: "PICO Connect"
        subtitle: VRChatTabController.picoFolder.length > 0
                  ? qsTr("Guided settings, PICO Connect has no documented settings file")
                  : qsTr("PICO Connect wasn't found on this PC")
        headerTrailing: MyPushButton {
            text: picoCard.expanded ? qsTr("Hide") : qsTr("Show")
            kind: "ghost"
            onClicked: picoCard.expanded = !picoCard.expanded
        }

        ColumnLayout {
            visible: picoCard.expanded
            Layout.fillWidth: true
            spacing: 0
            Note {
                Layout.topMargin: 0
                text: qsTr("Set these in PICO Connect on the PC. Resolution and bitrate apply after PICO Connect restarts.")
            }
            Repeater {
                model: [
                    [qsTr("Resolution"), qsTr("Ultra HD")],
                    [qsTr("Bitrate"), qsTr("150 Mbps. Try 200 to 250 with the PC on Ethernet, 300 only on a dedicated, stable Wi-Fi 6 or 6E network")],
                    [qsTr("Codec"), qsTr("HEVC when offered")],
                    [qsTr("Frame interpolation"), qsTr("Off")],
                    [qsTr("Color enhancement"), qsTr("Off or Standard")],
                    [qsTr("Frame buffering"), qsTr("Off")],
                    [qsTr("Image sharpening"), qsTr("30 to 40 %")],
                    [qsTr("Video super resolution"), qsTr("Off")],
                    [qsTr("Gamma"), "1.0"]
                ]
                delegate: KeyValueRow {
                    required property var modelData
                    required property int index
                    divider: index > 0
                    label: modelData[0]
                    value: modelData[1]
                }
            }
            Note {
                visible: VRChatTabController.picoFiles.length > 0
                text: qsTr("Files found, read only. None of them is changed because their format isn't documented:")
            }
            Repeater {
                model: VRChatTabController.picoFiles
                delegate: Text {
                    required property string modelData
                    Layout.fillWidth: true
                    text: modelData
                    color: Theme.textMuted
                    font.pointSize: Theme.fontCaption
                    elide: Text.ElideMiddle
                }
            }
        }
    }

    Card {
        id: adviceCard
        property bool expanded: false
        title: qsTr("Diagnostics and advice")
        subtitle: qsTr("Read only, nothing here is changed automatically")
        headerTrailing: MyPushButton {
            text: adviceCard.expanded ? qsTr("Hide") : qsTr("Show")
            kind: "ghost"
            onClicked: adviceCard.expanded = !adviceCard.expanded
        }

        ColumnLayout {
            visible: adviceCard.expanded
            Layout.fillWidth: true
            spacing: 0
            Text {
                text: qsTr("Busiest programs")
                color: Theme.textStrong
                font.pointSize: Theme.fontBody - 1
                font.weight: Font.DemiBold
            }
            Repeater {
                model: VRChatTabController.topProcesses
                delegate: KeyValueRow {
                    required property var modelData
                    required property int index
                    divider: index > 0
                    label: modelData.name
                    value: qsTr("%1 % CPU").arg(Number(modelData.cpu).toFixed(1))
                }
            }
            Text {
                Layout.topMargin: 16
                text: qsTr("In the BIOS, to test yourself")
                color: Theme.textStrong
                font.pointSize: Theme.fontBody - 1
                font.weight: Font.DemiBold
            }
            Checklist {
                Layout.topMargin: 6
                items: [qsTr("EXPO or XMP on. For DDR5 on Ryzen 9000: 6000 MT/s CL30, FCLK 2000 MHz."),
                        qsTr("Resizable BAR on."),
                        qsTr("PBO and Curve Optimizer: test step by step for stability, results vary from one chip to the next.")]
            }
            Note {
                Layout.topMargin: 12
                text: qsTr("VRChat is limited by its main thread. The settings above remove obstacles, but the biggest gain comes from showing fewer avatars and lowering PhysBones.")
            }
        }
    }

    // ------------------------------------------------------------ log
    Card {
        title: qsTr("Log")
        subtitle: qsTr("Every change with its previous and new value. Simulations are only shown here.")

        Text {
            visible: VRChatTabController.log.length === 0
            text: qsTr("Nothing changed yet.")
            color: Theme.textMuted
            font.pointSize: Theme.fontBody - 1
        }
        Repeater {
            model: VRChatTabController.log.slice(0, 60)
            delegate: Item {
                required property var modelData
                required property int index
                Layout.fillWidth: true
                implicitHeight: line.implicitHeight + 12
                Rectangle {
                    visible: index > 0
                    width: parent.width
                    height: 1
                    color: Theme.divider
                }
                RowLayout {
                    id: line
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 12
                    Text {
                        Layout.alignment: Qt.AlignTop
                        text: modelData.time
                        color: Theme.textMuted
                        font.pointSize: Theme.fontCaption
                        font.features: { "tnum": 1 }
                    }
                    Rectangle {
                        Layout.alignment: Qt.AlignTop
                        Layout.topMargin: 5
                        Layout.preferredWidth: 7
                        Layout.preferredHeight: 7
                        radius: 3.5
                        color: !modelData.ok ? Theme.danger
                             : modelData.action === "simulate" ? Theme.accent : Theme.success
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text {
                            Layout.fillWidth: true
                            text: (modelData.action === "simulate" ? qsTr("Simulation") + ": " : "") + modelData.title
                            color: Theme.text
                            font.pointSize: Theme.fontCaption + 0.5
                            font.weight: Font.Medium
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.fillWidth: true
                            visible: modelData.target.length > 0
                            text: modelData.target
                                  + (modelData.before.length > 0 || modelData.after.length > 0
                                     ? "   " + modelData.before + " → " + modelData.after : "")
                            color: Theme.textMuted
                            font.pointSize: Theme.fontCaption
                            elide: Text.ElideMiddle
                        }
                        Text {
                            Layout.fillWidth: true
                            visible: modelData.message.length > 0
                            text: modelData.message
                            color: modelData.ok ? Theme.textSecondary : Theme.danger
                            font.pointSize: Theme.fontCaption
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }
    }
}
