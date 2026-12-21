import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import ".."

// Application settings: language, startup, sounds, notifications, updates,
// shortcuts, backups and the advanced/legacy options.
TabPage {
    id: settingsTab
    title: qsTr("Settings")
    subtitle: qsTr("Language, startup, backups and application behavior")
    tabs: [qsTr("General"), qsTr("Advanced")]

    ScrollPage {
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            // ------------------------------------------------ general
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("General")
                iconName: "settings"

                SettingRow {
                    divider: false
                    iconName: "globe"
                    label: qsTr("Language")
                    description: OverlayController.languageAutomatic
                                 ? qsTr("Follows your PC: %1").arg(root.languageModel[root.currentLanguageIndex].name)
                                 : ""
                    MyComboBox {
                        Layout.preferredWidth: 200
                        model: [qsTr("Automatic")].concat(root.languageModel.map(function(l) { return l.name }))
                        currentIndex: OverlayController.languageAutomatic ? 0 : root.currentLanguageIndex + 1
                        onActivated: function(i) {
                            OverlayController.setLanguage(i === 0 ? "" : root.languageModel[i - 1].locale, true)
                        }
                    }
                }
                SettingRow {
                    iconName: "power"
                    label: qsTr("Start with SteamVR")
                    description: qsTr("Launches Advanced Settings automatically")
                    Toggle {
                        value: SettingsTabController.autoStartEnabled
                        onUserToggled: function(on) { SettingsTabController.setAutoStartEnabled(on, true) }
                    }
                }
                SettingRow {
                    iconName: "monitor"
                    label: qsTr("Desktop window")
                    description: qsTr("Also open this interface as a desktop window. Takes effect at next start.")
                    Toggle {
                        value: OverlayController.desktopModeToggle
                        onUserToggled: function(on) { OverlayController.setDesktopModeToggle(on, true) }
                    }
                }
                SettingRow {
                    iconName: "bell"
                    label: qsTr("Notifications")
                    description: qsTr("Confirmations, disconnects and low battery warnings")
                    Toggle {
                        value: Theme.notificationsEnabled
                        onUserToggled: function(on) { Theme.setNotificationsEnabled(on, true) }
                    }
                }
                SliderRow {
                    label: qsTr("Interface sounds")
                    description: qsTr("Volume of clicks and focus sounds")
                    from: 0
                    to: 1
                    stepSize: 0.05
                    buttonStep: 0.1
                    value: OverlayController.soundVolume
                    format: function(v) { return v <= 0.001 ? qsTr("Off") : Math.round(v * 100) + "%" }
                    onCommitted: function(v) { OverlayController.setSoundVolume(v, true) }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                spacing: Theme.spacing + 4

                // ------------------------------------------------ about
                Card {
                    title: qsTr("About")
                    subtitle: qsTr("Free software under the GPL-3.0 license")
                    iconName: "info"

                    SettingRow {
                        divider: false
                        label: qsTr("Version")
                        description: OverlayController.disableVersionCheck
                                     ? qsTr("Update check disabled")
                                     : OverlayController.versionCheckText
                        StatusPill {
                            compact: true
                            visible: OverlayController.newVersionDetected
                            status: "info"
                            text: qsTr("Update available")
                        }
                        Text {
                            text: OverlayController.getVersionString().length > 0
                                  ? OverlayController.getVersionString() : qsTr("Development build")
                            color: Theme.textSecondary
                            font.pointSize: Theme.fontBody - 1
                            font.features: { "tnum": 1 }
                        }
                    }
                    SettingRow {
                        label: qsTr("Check for updates")
                        Toggle {
                            value: !OverlayController.disableVersionCheck
                            onUserToggled: function(on) { OverlayController.setDisableVersionCheck(!on, true) }
                        }
                    }
                    SettingRow {
                        label: qsTr("Community links")
                        description: qsTr("Show the Discord and YouTube buttons")
                        Toggle {
                            value: !OverlayController.hideSocials
                            onUserToggled: function(on) { OverlayController.setHideSocials(!on, true) }
                        }
                    }
                    RowLayout {
                        visible: !OverlayController.hideSocials
                        Layout.topMargin: 10
                        spacing: 10
                        MyPushButton {
                            text: "Discord"
                            iconName: "brandDiscord"
                            onClicked: Qt.openUrlExternally(root.discordUrl)
                        }
                        MyPushButton {
                            text: "YouTube"
                            iconName: "brandYoutube"
                            onClicked: Qt.openUrlExternally("https://www.youtube.com/@OVRAdvancedSettings")
                        }
                        MyPushButton {
                            text: "GitHub"
                            iconName: "brandGithub"
                            onClicked: Qt.openUrlExternally("https://github.com/OpenVR-Advanced-Settings/OpenVR-AdvancedSettings")
                        }
                    }

                    // Credits required by the licenses of bundled resources,
                    // see THIRD_PARTY_NOTICES.md next to the executable.
                    Text {
                        Layout.fillWidth: true
                        Layout.topMargin: 16
                        text: qsTr("Credits")
                        color: Theme.textSecondary
                        font.pointSize: Theme.fontCaption
                        font.weight: Font.DemiBold
                    }
                    KeyValueRow {
                        divider: false
                        label: qsTr("Interface icons")
                        value: "Uicons by Flaticon"
                    }
                    KeyValueRow {
                        label: qsTr("Brand logos")
                        value: qsTr("Simple Icons, CC0")
                    }
                    KeyValueRow {
                        label: qsTr("Typeface")
                        value: qsTr("Inter, SIL Open Font License")
                    }
                    MyPushButton {
                        Layout.topMargin: 4
                        kind: "link"
                        text: qsTr("Third-party notices")
                        iconName: "chevronRight"
                        onClicked: Qt.openUrlExternally(OverlayController.thirdPartyNoticesUrl())
                    }
                }

                // ------------------------------------------------ shortcuts
                Card {
                    title: qsTr("Shortcuts")
                    subtitle: qsTr("Controller shortcuts (space drag, turning, push-to-talk, keyboard keys…) are SteamVR bindings")
                    iconName: "keyboard"
                    RowLayout {
                        spacing: 10
                        MyPushButton {
                            text: qsTr("Edit shortcuts")
                            iconName: "external"
                            onClicked: SteamVRTabController.launchBindingUI()
                        }
                        MyPushButton {
                            text: qsTr("Keyboard utilities")
                            kind: "link"
                            iconName: "chevronRight"
                            onClicked: root.showTab("controllers", 2)
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            // ------------------------------------------------ data
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Backups & data")
                iconName: "archive"
                SettingRow {
                    divider: false
                    label: qsTr("Daily automatic backup")
                    Toggle {
                        value: DiagnosticsTabController.autoBackupEnabled
                        onUserToggled: function(on) { DiagnosticsTabController.setAutoBackupEnabled(on, true) }
                    }
                }
                SettingRow {
                    label: qsTr("Backups, restore and reset")
                    MyPushButton {
                        text: qsTr("Open")
                        kind: "link"
                        iconName: "chevronRight"
                        onClicked: root.showTab("diagnostics", 3)
                    }
                }
                SettingRow {
                    label: qsTr("Log files")
                    MyPushButton {
                        text: qsTr("Open folder")
                        iconName: "folder"
                        onClicked: OverlayController.openLogFolder()
                    }
                }
            }

            // ------------------------------------------------ quit
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Application")
                iconName: "power"
                SettingRow {
                    divider: false
                    label: qsTr("Safe Mode at next start")
                    description: qsTr("For troubleshooting: skips automatic profiles and per-game bindings once")
                    Toggle {
                        value: DiagnosticsTabController.safeModeNextStart
                        onUserToggled: function(on) { DiagnosticsTabController.setSafeModeNextStart(on, true) }
                    }
                }
                SettingRow {
                    label: qsTr("Quit Advanced Settings")
                    description: qsTr("Settings are saved. SteamVR restarts it next time if autostart is on.")
                    MyPushButton {
                        text: qsTr("Quit")
                        kind: "danger"
                        iconName: "power"
                        onClicked: root.confirm(qsTr("Quit Advanced Settings?"),
                                                qsTr("Features such as space drag and push-to-talk stop until it's started again."),
                                                qsTr("Quit"), true,
                                                function() { OverlayController.exitApp() })
                    }
                }
            }
        }
    }

    SettingsPage {
        stackView: mainView
        embedded: true
    }
}
