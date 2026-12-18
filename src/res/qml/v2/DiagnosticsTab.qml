import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import ".."

// Stability and diagnostics: health checks, device monitoring, the
// warning/error log, reports, backups, resets and Safe Mode.
TabPage {
    id: diag
    title: qsTr("Stability & Diagnostics")
    subtitle: DiagnosticsTabController.steamVRConnected
              ? qsTr("SteamVR %1 · %2").arg(DiagnosticsTabController.runtimeVersion)
                                       .arg(DiagnosticsTabController.graphicsBackend)
              : qsTr("SteamVR is not running")
    tabs: [qsTr("Health"), qsTr("Devices"), qsTr("Log"), qsTr("Backups & recovery")]

    headerTrailing: [
        MyPushButton {
            text: qsTr("Export report")
            iconName: "export"
            onClicked: DiagnosticsTabController.exportReport()
        }
    ]

    function severityIcon(s) { return s >= 2 ? "error" : s === 1 ? "alert" : "info" }
    function severityColor(s) { return s >= 2 ? Theme.danger : s === 1 ? Theme.warning : Theme.accent }

    function runAction(action) {
        if (action === "safeMode") diag.showTab(3)
        else if (action.length > 0) root.showTab(action)
    }

    // ================================================================ health
    ScrollPage {
        Banner {
            tone: DiagnosticsTabController.healthLevel === 2 ? "error"
                : DiagnosticsTabController.healthLevel === 1 ? "warn" : "ok"
            title: DiagnosticsTabController.healthLevel === 2 ? qsTr("Problems need your attention")
                 : DiagnosticsTabController.healthLevel === 1 ? qsTr("Some settings deserve a look")
                 : qsTr("Everything looks healthy")
            text: qsTr("Checks run automatically every few seconds. %1 warning(s) and %2 error(s) were logged this session.")
                  .arg(DiagnosticsTabController.sessionWarnings).arg(DiagnosticsTabController.sessionErrors)
            MyPushButton {
                text: qsTr("Check now")
                iconName: "refresh"
                onClicked: {
                    DiagnosticsTabController.refreshDevices()
                    DiagnosticsTabController.runChecks()
                    root.toast(qsTr("Checks completed"), 0)
                }
            }
        }

        Banner {
            visible: DiagnosticsTabController.safeModeActive
            tone: "warn"
            iconName: "shield"
            title: qsTr("Safe Mode is active")
            text: qsTr("Automatic chaperone profiles and per-game bindings are not applied this session. Restart normally once the problem is solved.")
        }

        Card {
            title: qsTr("Checks")
            subtitle: qsTr("Configuration consistency, runtime state and recent events")
            iconName: "shield"
            active: DiagnosticsTabController.issues.length === 0

            Repeater {
                model: DiagnosticsTabController.issues
                delegate: SettingRow {
                    required property var modelData
                    required property int index
                    divider: index > 0
                    iconName: diag.severityIcon(modelData.severity)
                    label: modelData.title
                    description: modelData.detail
                    MyPushButton {
                        visible: modelData.action.length > 0
                        text: qsTr("Fix")
                        kind: "ghost"
                        iconName: "chevronRight"
                        onClicked: diag.runAction(modelData.action)
                    }
                }
            }
            Text {
                visible: DiagnosticsTabController.issues.length === 0
                Layout.fillWidth: true
                text: qsTr("No problems found. Settings are consistent and SteamVR responds normally.")
                color: Theme.textSecondary
                font.pointSize: Theme.fontBody - 1
                wrapMode: Text.WordWrap
            }
        }

        Card {
            title: qsTr("Environment")
            subtitle: qsTr("Included in diagnostic reports")
            iconName: "info"
            SettingRow {
                divider: false
                label: qsTr("SteamVR")
                Text {
                    text: DiagnosticsTabController.steamVRConnected
                          ? DiagnosticsTabController.runtimeVersion : qsTr("Not running")
                    color: Theme.textSecondary
                    font.pointSize: Theme.fontBody - 1
                }
            }
            SettingRow {
                label: qsTr("Graphics backend")
                Text {
                    text: DiagnosticsTabController.graphicsBackend.length > 0
                          ? DiagnosticsTabController.graphicsBackend : "–"
                    color: Theme.textSecondary
                    font.pointSize: Theme.fontBody - 1
                }
            }
            SettingRow {
                label: qsTr("Application version")
                Text {
                    text: OverlayController.getVersionString()
                    color: Theme.textSecondary
                    font.pointSize: Theme.fontBody - 1
                }
            }
            SettingRow {
                label: qsTr("Settings file")
                description: DiagnosticsTabController.settingsFilePath
            }
            SettingRow {
                label: qsTr("Last report")
                description: DiagnosticsTabController.lastReportPath.length > 0
                             ? DiagnosticsTabController.lastReportPath
                             : qsTr("No report exported yet")
                MyPushButton {
                    text: qsTr("Open folder")
                    iconName: "folder"
                    onClicked: DiagnosticsTabController.openReportFolder()
                }
            }
        }
    }

    // =============================================================== devices
    ScrollPage {
        GridLayout {
            Layout.fillWidth: true
            columns: 4
            columnSpacing: Theme.spacing
            rowSpacing: Theme.spacing
            StatTile {
                label: qsTr("Headset")
                iconName: "headset"
                value: DiagnosticsTabController.hmdConnected ? qsTr("OK") : qsTr("Missing")
                status: DiagnosticsTabController.hmdConnected ? "ok" : "error"
            }
            StatTile {
                label: qsTr("Controllers")
                iconName: "controller"
                value: DiagnosticsTabController.controllerCount
            }
            StatTile {
                label: qsTr("Trackers")
                iconName: "tracker"
                value: DiagnosticsTabController.trackerCount
            }
            StatTile {
                label: qsTr("Base stations")
                iconName: "basestation"
                value: DiagnosticsTabController.baseStationCount
            }
        }

        Card {
            title: qsTr("Tracked devices")
            subtitle: qsTr("Live state reported by SteamVR")
            iconName: "headset"
            Repeater {
                model: DiagnosticsTabController.devices
                delegate: SettingRow {
                    required property var modelData
                    required property int index
                    divider: index > 0
                    iconName: modelData.type === "hmd" ? "headset"
                            : modelData.type === "tracker" ? "tracker"
                            : modelData.type === "basestation" ? "basestation" : "controller"
                    label: modelData.name
                    description: (modelData.serial.length > 0 ? modelData.serial + " · " : "")
                                 + (modelData.connected ? modelData.tracking : qsTr("disconnected"))
                    BatteryIndicator {
                        visible: modelData.battery >= 0
                        level: modelData.battery
                        charging: modelData.charging
                    }
                    StatusPill {
                        compact: true
                        status: !modelData.connected ? "error"
                              : (modelData.tracking === "ok" || modelData.type === "basestation") ? "ok" : "warn"
                        text: !modelData.connected ? qsTr("Offline")
                            : (modelData.tracking === "ok" || modelData.type === "basestation") ? qsTr("OK") : qsTr("Check")
                    }
                }
            }
            Text {
                visible: DiagnosticsTabController.devices.length === 0
                Layout.fillWidth: true
                text: DiagnosticsTabController.steamVRConnected
                      ? qsTr("No tracked devices reported yet.")
                      : qsTr("Start SteamVR to see your devices.")
                color: Theme.textMuted
                font.pointSize: Theme.fontBody - 1
            }
        }

        Card {
            title: qsTr("Connection events")
            subtitle: qsTr("Devices that connected, disconnected or ran low this session")
            iconName: "clock"
            Repeater {
                model: DiagnosticsTabController.deviceEvents
                delegate: SettingRow {
                    required property var modelData
                    required property int index
                    divider: index > 0
                    iconName: diag.severityIcon(modelData.severity)
                    label: modelData.text
                    Text {
                        text: modelData.time
                        color: Theme.textMuted
                        font.pointSize: Theme.fontCaption
                    }
                }
            }
            Text {
                visible: DiagnosticsTabController.deviceEvents.length === 0
                Layout.fillWidth: true
                text: qsTr("No connection changes so far.")
                color: Theme.textMuted
                font.pointSize: Theme.fontBody - 1
            }
        }
    }

    // =================================================================== log
    ScrollPage {
        Card {
            title: qsTr("Warnings and errors")
            subtitle: qsTr("The latest 250 messages of this session. The full log is in the log folder.")
            iconName: "diagnostics"
            headerTrailing: [
                MyPushButton {
                    text: qsTr("Refresh")
                    iconName: "refresh"
                    kind: "ghost"
                    onClicked: DiagnosticsTabController.refreshLog()
                },
                MyPushButton {
                    text: qsTr("Clear")
                    iconName: "trash"
                    kind: "ghost"
                    enabled: DiagnosticsTabController.logEntries.length > 0
                    onClicked: DiagnosticsTabController.clearLog()
                },
                MyPushButton {
                    text: qsTr("Log folder")
                    iconName: "folder"
                    onClicked: OverlayController.openLogFolder()
                }
            ]

            Repeater {
                model: DiagnosticsTabController.logEntries
                delegate: RowLayout {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 12
                    Rectangle {
                        Layout.alignment: Qt.AlignTop
                        Layout.topMargin: 6
                        Layout.preferredWidth: 8
                        Layout.preferredHeight: 8
                        radius: 4
                        color: modelData.severity >= 2 ? Theme.danger : Theme.warning
                    }
                    Text {
                        Layout.alignment: Qt.AlignTop
                        text: modelData.time
                        color: Theme.textMuted
                        font.pointSize: Theme.fontCaption
                        font.family: "monospace"
                    }
                    Text {
                        Layout.fillWidth: true
                        text: modelData.message
                        color: Theme.text
                        font.pointSize: Theme.fontCaption
                        font.family: "monospace"
                        wrapMode: Text.WrapAnywhere
                        maximumLineCount: 4
                        elide: Text.ElideRight
                    }
                }
            }
            Banner {
                visible: DiagnosticsTabController.logEntries.length === 0
                tone: "ok"
                title: qsTr("No warnings or errors")
                text: qsTr("Nothing went wrong in this session.")
            }
        }
    }

    // ============================================================ recovery
    ScrollPage {
        Banner {
            visible: DiagnosticsTabController.pendingMaintenance
            tone: "warn"
            iconName: "restore"
            title: qsTr("Pending until next start")
            text: DiagnosticsTabController.pendingMaintenanceSummary
            MyPushButton {
                text: qsTr("Cancel")
                onClicked: DiagnosticsTabController.cancelPendingMaintenance()
            }
            MyPushButton {
                text: qsTr("Restart now")
                kind: "primary"
                onClicked: root.confirm(qsTr("Close Advanced Settings?"),
                                        qsTr("The change is applied the next time it starts. SteamVR starts it again automatically if autostart is enabled."),
                                        qsTr("Close"), false,
                                        function() { OverlayController.exitApp() })
            }
        }

        Card {
            title: qsTr("Backups")
            subtitle: qsTr("Copies of your Advanced Settings configuration")
            iconName: "archive"
            headerTrailing: [
                MyPushButton {
                    text: qsTr("Back up now")
                    iconName: "plus"
                    kind: "primary"
                    onClicked: DiagnosticsTabController.createBackup()
                }
            ]

            SettingRow {
                divider: false
                label: qsTr("Daily automatic backup")
                description: qsTr("Keeps the ten most recent automatic copies")
                Toggle {
                    value: DiagnosticsTabController.autoBackupEnabled
                    onUserToggled: function(on) { DiagnosticsTabController.setAutoBackupEnabled(on, true) }
                }
            }

            Repeater {
                model: DiagnosticsTabController.backups
                delegate: SettingRow {
                    required property var modelData
                    iconName: modelData.automatic ? "clock" : "archive"
                    label: modelData.date
                    description: modelData.kind + " · " + Math.max(1, Math.round(modelData.sizeKb)) + " KB"
                    MyPushButton {
                        text: qsTr("Restore")
                        iconName: "restore"
                        onClicked: root.confirm(qsTr("Restore this backup?"),
                                                qsTr("Settings from %1 replace the current ones the next time Advanced Settings starts. A copy of the current settings is kept.").arg(modelData.date),
                                                qsTr("Restore"), false,
                                                function() { DiagnosticsTabController.stageRestore(modelData.fileName) })
                    }
                    MyPushButton {
                        text: ""
                        iconName: "trash"
                        kind: "ghost"
                        Layout.preferredWidth: Theme.controlHeight
                        onClicked: root.confirm(qsTr("Delete this backup?"),
                                                qsTr("The backup from %1 is removed permanently.").arg(modelData.date),
                                                qsTr("Delete"), true,
                                                function() { DiagnosticsTabController.deleteBackup(modelData.fileName) })
                    }
                }
            }
            Text {
                visible: DiagnosticsTabController.backups.length === 0
                Layout.fillWidth: true
                Layout.topMargin: 8
                text: qsTr("No backups yet.")
                color: Theme.textMuted
                font.pointSize: Theme.fontBody - 1
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Reset a section")
                subtitle: qsTr("Puts one group of settings back to its defaults at next start")
                iconName: "restore"

                Repeater {
                    model: DiagnosticsTabController.resettableSections
                    delegate: SettingRow {
                        required property var modelData
                        required property int index
                        divider: index > 0
                        label: modelData.name
                        MyPushButton {
                            text: qsTr("Reset")
                            kind: "ghost"
                            onClicked: root.confirm(qsTr("Reset %1?").arg(modelData.name),
                                                    qsTr("These settings return to their defaults the next time Advanced Settings starts. A backup is made first."),
                                                    qsTr("Reset"), true,
                                                    function() { DiagnosticsTabController.stageSectionReset(modelData.group) })
                        }
                    }
                }
            }

            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Safe Mode")
                subtitle: qsTr("Starts without automatic profiles and per-game bindings")
                iconName: "shield"
                active: DiagnosticsTabController.safeModeActive

                SettingRow {
                    divider: false
                    label: qsTr("Current session")
                    StatusPill {
                        compact: true
                        status: DiagnosticsTabController.safeModeActive ? "warn" : "ok"
                        text: DiagnosticsTabController.safeModeActive ? qsTr("Safe Mode") : qsTr("Normal")
                    }
                }
                SettingRow {
                    label: qsTr("Use Safe Mode at next start")
                    description: qsTr("Applies once, the following start is normal again. Also available with --safe-mode.")
                    Toggle {
                        value: DiagnosticsTabController.safeModeNextStart
                        onUserToggled: function(on) { DiagnosticsTabController.setSafeModeNextStart(on, true) }
                    }
                }
            }
        }
    }
}
