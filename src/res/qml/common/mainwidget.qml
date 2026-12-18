import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ".."
import "../utilities_page"
import "../audio_page"
import "../motion_page"
import "../orient_page"
import "../video_page"
import "../chaperone_page"
import "../steamvr_page"
import "../rotation_page"
import "../steamvr_page/steamvr_additional"
import "../v2"
import ovras.advsettings

// V2 application shell: navigation rail on the left, tab pages on the right,
// toasts and confirmations on top. Rendered into the SteamVR dashboard
// overlay, or into a desktop window in desktop mode.
Rectangle {
    id: root
    color: Theme.background
    width: 1400
    height: 800

    readonly property string discordUrl: "https://discord.gg/CX8Kh8G"

    // Languages offered in Settings > General. locale must match the
    // suffix of a translations/AdvancedSettings_<locale>.ts file ("en" is the source language).
    // Names are intentionally not wrapped in qsTr so each language shows in its own script.
    property var languageModel: [
        { code: "EN", locale: "en", name: "English" },
        { code: "JA", locale: "ja", name: "日本語" },
        { code: "ZH-TW", locale: "zh_TW", name: "繁體中文" },
        { code: "ZH-CN", locale: "zh_CN", name: "简体中文" },
        { code: "FR", locale: "fr", name: "Français" },
        { code: "RU", locale: "ru", name: "Русский" },
        { code: "ES", locale: "es", name: "Español" }
    ]
    property int currentLanguageIndex: Math.max(0, languageModel.findIndex(function(l) {
        return l.locale === OverlayController.language
    }))

    property int currentNavIndex: 0

    property var navModel: [
        { key: "dashboard", text: qsTr("Dashboard"), icon: "dashboard", page: dashboardTab },
        { key: "performance", text: qsTr("Performance"), icon: "performance", page: performanceTab },
        { key: "visuals", text: qsTr("Visuals & Overlay"), icon: "visuals", page: visualsTab },
        { key: "diagnostics", text: qsTr("Diagnostics"), icon: "diagnostics", page: diagnosticsTab },
        { key: "playspace", text: qsTr("Playspace"), icon: "playspace", page: playspaceTab, separator: true },
        { key: "audio", text: qsTr("Audio"), icon: "audio", page: audioTab },
        { key: "controllers", text: qsTr("Controllers"), icon: "controllers", page: controllersTab },
        { key: "profiles", text: qsTr("Profiles"), icon: "profiles", page: profilesTab, separator: true },
        { key: "settings", text: qsTr("Settings"), icon: "settings", page: settingsTab }
    ]

    // Opens a top level tab by key, optionally on one of its sub-tabs.
    function showTab(key, subIndex) {
        for (var i = 0; i < navModel.length; ++i) {
            if (navModel[i].key === key) {
                showNavIndex(i)
                if (subIndex !== undefined && navModel[i].page.showTab) {
                    navModel[i].page.showTab(subIndex)
                }
                return
            }
        }
    }

    function showNavIndex(index) {
        var entry = navModel[index]
        currentNavIndex = index
        if (mainView.depth !== 1 || mainView.currentItem !== entry.page) {
            OverlayController.playFocusChangedSound()
            mainView.replace(null, entry.page)
        }
    }

    function toast(message, severity) {
        toastHost.show(message, severity === undefined ? 0 : severity)
    }

    function confirm(title, text, confirmText, danger, callback) {
        confirmDialog.ask(title, text, confirmText, danger, callback)
    }

    //Quirky work-around, handles focus issues with text boxes, so they can behave as expected
    Item {
        anchors.fill: parent
        z: 1000
        PointHandler {
            onActiveChanged: {
                if (!active) {
                    return
                }
                var pressPos = point.scenePosition
                var item = root.Window.activeFocusItem
                if (item && item.keyBoardUID !== undefined
                        && !item.contains(item.mapFromItem(null, pressPos))) {
                    item.focus = false
                }
            }
        }
    }

    // ------------------------------------------------------------ nav rail
    Rectangle {
        id: navRail
        width: 264
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        color: Theme.surface

        Rectangle {
            anchors.right: parent.right
            width: 1
            height: parent.height
            color: Theme.divider
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.topMargin: 26
            anchors.bottomMargin: 18
            spacing: 0

            // Brand
            RowLayout {
                Layout.leftMargin: 22
                Layout.rightMargin: 18
                Layout.bottomMargin: 22
                spacing: 12
                Rectangle {
                    Layout.preferredWidth: 42
                    Layout.preferredHeight: 42
                    radius: Theme.radiusSmall + 2
                    gradient: Gradient {
                        orientation: Gradient.Vertical
                        GradientStop { position: 0.0; color: Theme.accentHover }
                        GradientStop { position: 1.0; color: Theme.mix(Theme.accent, "#000000", 0.25) }
                    }
                    Icon {
                        anchors.centerIn: parent
                        name: "headset"
                        color: Theme.onAccent
                        size: 26
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 0
                    Text {
                        Layout.fillWidth: true
                        text: "Advanced Settings"
                        color: Theme.textStrong
                        font.pointSize: Theme.fontBody - 2
                        font.weight: Font.Bold
                        elide: Text.ElideRight
                    }
                    RowLayout {
                        spacing: 6
                        Text {
                            text: "OpenVR"
                            color: Theme.textMuted
                            font.pointSize: Theme.fontCaption
                        }
                        Rectangle {
                            implicitWidth: v2Label.implicitWidth + 10
                            implicitHeight: v2Label.implicitHeight + 2
                            radius: 4
                            color: Theme.accentSoft
                            Text {
                                id: v2Label
                                anchors.centerIn: parent
                                text: "V2"
                                color: Theme.accent
                                font.pointSize: Theme.fontCaption - 1
                                font.weight: Font.Bold
                            }
                        }
                    }
                }
            }

            Repeater {
                model: root.navModel
                delegate: ColumnLayout {
                    id: navEntry
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 0

                    Rectangle {
                        visible: navEntry.modelData.separator === true
                        Layout.fillWidth: true
                        Layout.leftMargin: 24
                        Layout.rightMargin: 24
                        Layout.topMargin: 8
                        Layout.bottomMargin: 8
                        Layout.preferredHeight: 1
                        color: Theme.divider
                    }

                    Button {
                        id: navButton
                        Layout.fillWidth: true
                        Layout.leftMargin: 12
                        Layout.rightMargin: 12
                        Layout.preferredHeight: Math.round(50 * Theme.elementScale)
                        hoverEnabled: true
                        readonly property bool selected: navEntry.index === root.currentNavIndex
                        leftPadding: 14
                        rightPadding: 12

                        background: Rectangle {
                            radius: Theme.radiusSmall + 2
                            color: navButton.selected ? Theme.accentSoft
                                 : (navButton.hovered || navButton.activeFocus) ? Theme.hover : "transparent"
                            Behavior on color { ColorAnimation { duration: Theme.durationFast } }
                            Rectangle {
                                visible: navButton.selected
                                x: -12
                                anchors.verticalCenter: parent.verticalCenter
                                width: 4
                                height: parent.height * 0.56
                                radius: 2
                                color: Theme.accent
                            }
                        }

                        contentItem: RowLayout {
                            spacing: 14
                            Icon {
                                name: navEntry.modelData.icon
                                size: 23
                                color: navButton.selected ? Theme.accent : Theme.textSecondary
                            }
                            Text {
                                Layout.fillWidth: true
                                text: navEntry.modelData.text
                                color: navButton.selected ? Theme.textStrong
                                     : navButton.hovered ? Theme.text : Theme.textSecondary
                                font.pointSize: Theme.fontBody - 1
                                font.weight: navButton.selected ? Font.DemiBold : Font.Normal
                                elide: Text.ElideRight
                            }
                            // Health badge on Diagnostics.
                            Rectangle {
                                visible: navEntry.modelData.key === "diagnostics"
                                         && DiagnosticsTabController.healthLevel > 0
                                Layout.preferredWidth: 9
                                Layout.preferredHeight: 9
                                radius: 4.5
                                color: DiagnosticsTabController.healthLevel > 1 ? Theme.danger : Theme.warning
                            }
                        }

                        onHoveredChanged: {
                            if (hovered && !(Window.activeFocusItem && Window.activeFocusItem.keyBoardUID !== undefined)) {
                                forceActiveFocus()
                            } else {
                                focus = false
                            }
                        }
                        onClicked: root.showNavIndex(navEntry.index)
                    }
                }
            }

            Item { Layout.fillHeight: true }

            // Runtime status footer
            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 14
                Layout.rightMargin: 14
                implicitHeight: footerColumn.implicitHeight + 24
                radius: Theme.radius
                color: Theme.surfaceAlt
                border.width: 1
                border.color: Theme.divider

                ColumnLayout {
                    id: footerColumn
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 8
                    RowLayout {
                        spacing: 8
                        Rectangle {
                            Layout.preferredWidth: 10
                            Layout.preferredHeight: 10
                            radius: 5
                            color: DiagnosticsTabController.steamVRConnected
                                   ? (DiagnosticsTabController.hmdConnected ? Theme.success : Theme.warning)
                                   : Theme.danger
                        }
                        Text {
                            Layout.fillWidth: true
                            text: !DiagnosticsTabController.steamVRConnected ? qsTr("SteamVR not running")
                                : DiagnosticsTabController.hmdConnected ? qsTr("SteamVR running")
                                : qsTr("Headset not detected")
                            color: Theme.text
                            font.pointSize: Theme.fontCaption + 1
                            font.weight: Font.DemiBold
                            elide: Text.ElideRight
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        visible: PerformanceTabController.hmdModel.length > 0
                        text: PerformanceTabController.hmdModel
                              + (PerformanceTabController.refreshRate > 0
                                 ? "  ·  " + Math.round(PerformanceTabController.refreshRate) + " Hz" : "")
                        color: Theme.textMuted
                        font.pointSize: Theme.fontCaption
                        elide: Text.ElideRight
                    }
                    StatusPill {
                        visible: DiagnosticsTabController.safeModeActive
                        status: "warn"
                        compact: true
                        text: qsTr("Safe Mode")
                    }
                }
            }

            Text {
                Layout.leftMargin: 26
                Layout.topMargin: 10
                text: "v" + applicationVersion
                color: Theme.textDisabled
                font.pointSize: Theme.fontCaption - 1
            }
        }
    }

    // ------------------------------------------------------------ pages
    property DashboardTab dashboardTab: DashboardTab { visible: false }
    property PerformanceTab performanceTab: PerformanceTab { visible: false }
    property VisualsTab visualsTab: VisualsTab { visible: false }
    property DiagnosticsTab diagnosticsTab: DiagnosticsTab { visible: false }
    property PlayspaceTab playspaceTab: PlayspaceTab { visible: false }
    property AudioTab audioTab: AudioTab { visible: false }
    property ControllersTab controllersTab: ControllersTab { visible: false }
    property ProfilesTab profilesTab: ProfilesTab { visible: false }
    property SettingsTab settingsTab: SettingsTab { visible: false }

    // Pushed by the SteamVR page.
    property SteamVRTXRXPage steamVRTXRXPage: SteamVRTXRXPage {
        stackView: mainView
        visible: false
    }

    StackView {
        id: mainView
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.left: navRail.right
        anchors.right: parent.right
        clip: true

        replaceEnter: Transition {
            ParallelAnimation {
                PropertyAction { property: "x"; value: 0 }
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationNormal; easing.type: Easing.OutCubic }
                NumberAnimation { property: "y"; from: Theme.animationsEnabled ? 14 : 0; to: 0; duration: Theme.durationNormal; easing.type: Easing.OutCubic }
            }
        }
        replaceExit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.durationFast }
        }
        pushEnter: Transition {
            PropertyAction { property: "opacity"; value: 1 }
            NumberAnimation { property: "x"; from: mainView.width * 0.25; to: 0; duration: Theme.durationNormal; easing.type: Easing.OutCubic }
        }
        pushExit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.durationFast }
        }
        popEnter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.durationNormal }
        }
        popExit: Transition {
            NumberAnimation { property: "x"; from: 0; to: mainView.width * 0.25; duration: Theme.durationNormal; easing.type: Easing.OutCubic }
        }

        initialItem: dashboardTab
    }

    ToastHost {
        id: toastHost
        anchors.fill: parent
        z: 50
    }

    ConfirmPopup {
        id: confirmDialog
    }

    // Notifications from the C++ side.
    Connections {
        target: PerformanceTabController
        function onNotify(message, severity) { root.toast(message, severity) }
    }
    Connections {
        target: DiagnosticsTabController
        function onNotify(message, severity) { root.toast(message, severity) }
    }
    Connections {
        target: ProfilesTabController
        function onNotify(message, severity) { root.toast(message, severity) }
    }
}
