import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import "../video_page"
import ".."

// Interface appearance (theme, accent, shapes, sizes, overlay) and the
// headset display adjustments (brightness, color, overlay method).
TabPage {
    id: visuals
    title: qsTr("Visuals & Overlay")
    subtitle: qsTr("Customize this overlay and adjust the headset image")
    tabs: [qsTr("Interface"), qsTr("Headset display")]

    readonly property var themeModes: [
        { mode: 0, name: qsTr("Dark"), icon: "moon", bg: "#12151b", card: "#1c2028", text: "#e8ecf2" },
        { mode: 1, name: qsTr("Light"), icon: "sun", bg: "#eef1f5", card: "#ffffff", text: "#1a1f29" },
        { mode: 2, name: qsTr("AMOLED"), icon: "contrast", bg: "#000000", card: "#0c0d10", text: "#f2f4f8" }
    ]
    readonly property var tints: [
        { name: qsTr("Graphite"), color: "#5b7aa8" },
        { name: qsTr("Slate"), color: "#2f6bff" },
        { name: qsTr("Violet"), color: "#8b5cf6" },
        { name: qsTr("Carbon"), color: "#808080" }
    ]

    ScrollPage {
        // ------------------------------------------------ theme
        Card {
            title: qsTr("Theme")
            subtitle: qsTr("AMOLED uses true black, ideal for OLED headsets and low light")
            iconName: "palette"

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Repeater {
                    model: visuals.themeModes
                    delegate: Button {
                        id: themeButton
                        required property var modelData
                        readonly property bool selected: Theme.themeMode === modelData.mode
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: 148
                        hoverEnabled: true
                        padding: 12
                        background: Rectangle {
                            radius: Theme.radius
                            color: themeButton.selected ? Theme.accentSoft
                                 : themeButton.hovered ? Theme.controlHover : Theme.surfaceAlt
                            border.width: themeButton.selected ? 2 : 1
                            border.color: themeButton.selected ? Theme.accent : Theme.cardBorder
                        }
                        contentItem: ColumnLayout {
                            spacing: 10
                            // Miniature of the theme: page, card and text lines.
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 80
                                radius: Math.max(4, Theme.radiusSmall)
                                color: themeButton.modelData.bg
                                border.width: 1
                                border.color: Theme.cardBorder
                                Rectangle {
                                    x: 12; y: 12
                                    width: parent.width - 24
                                    height: parent.height - 24
                                    radius: 6
                                    color: themeButton.modelData.card
                                    Column {
                                        x: 10; y: 10
                                        spacing: 6
                                        Rectangle { width: 70; height: 6; radius: 3; color: themeButton.modelData.text }
                                        Rectangle { width: 46; height: 6; radius: 3; color: themeButton.modelData.text; opacity: 0.45 }
                                        Rectangle { width: 28; height: 10; radius: 5; color: Theme.accent }
                                    }
                                }
                            }
                            RowLayout {
                                spacing: 8
                                Icon {
                                    name: themeButton.modelData.icon
                                    size: 18
                                    color: themeButton.selected ? Theme.accent : Theme.textSecondary
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: themeButton.modelData.name
                                    color: Theme.textStrong
                                    font.pointSize: Theme.fontBody
                                    font.weight: Font.DemiBold
                                }
                                Icon {
                                    visible: themeButton.selected
                                    name: "check"
                                    size: 18
                                    color: Theme.accent
                                }
                            }
                        }
                        onClicked: {
                            OverlayController.playActivationSound()
                            Theme.setThemeMode(modelData.mode, true)
                        }
                    }
                }
            }

            SettingRow {
                Layout.topMargin: 8
                label: qsTr("Surface tint")
                description: qsTr("Subtle color cast of backgrounds and cards")
                Repeater {
                    model: visuals.tints
                    delegate: Chip {
                        required property var modelData
                        required property int index
                        text: modelData.name
                        swatch: modelData.color
                        selected: Theme.surfaceTint === index
                        onClicked: Theme.setSurfaceTint(index, true)
                    }
                }
            }
        }

        // ------------------------------------------------ accent
        Card {
            title: qsTr("Accent color")
            subtitle: qsTr("Used for selections, active cards, switches and sliders")
            iconName: "sparkle"

            Flow {
                Layout.fillWidth: true
                spacing: 12
                Repeater {
                    model: Theme.accentPresets()
                    delegate: Button {
                        id: swatchButton
                        required property string modelData
                        readonly property bool selected: Theme.accentColorName.toLowerCase() === modelData.toLowerCase()
                        width: 52
                        height: 52
                        hoverEnabled: true
                        background: Rectangle {
                            radius: 26
                            color: "transparent"
                            border.width: swatchButton.selected ? 3 : (swatchButton.hovered ? 2 : 0)
                            border.color: swatchButton.selected ? Theme.textStrong : Theme.textMuted
                            Rectangle {
                                anchors.centerIn: parent
                                width: 38
                                height: 38
                                radius: 19
                                color: swatchButton.modelData
                            }
                        }
                        contentItem: Item {
                            Icon {
                                anchors.centerIn: parent
                                visible: swatchButton.selected
                                name: "check"
                                size: 20
                                color: "#ffffff"
                            }
                        }
                        onClicked: {
                            OverlayController.playActivationSound()
                            Theme.setAccentColorName(modelData, true)
                        }
                    }
                }
            }

            SettingRow {
                Layout.topMargin: 8
                label: qsTr("Custom color")
                description: qsTr("Hex code such as #3d9bff. Invalid values are ignored.")
                Rectangle {
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    radius: 14
                    color: Theme.accent
                }
                MyTextField {
                    id: accentField
                    keyBoardUID: 2001
                    Layout.preferredWidth: 150
                    text: Theme.accentColorName
                    function onInputEvent(input) {
                        var value = input.trim()
                        if (value.length > 0 && value[0] !== "#") value = "#" + value
                        if (/^#([0-9a-fA-F]{6})$/.test(value)) {
                            Theme.setAccentColorName(value, true)
                        } else if (value !== Theme.accentColorName) {
                            root.toast(qsTr("“%1” isn't a valid color code.").arg(input), 2)
                        }
                        text = Theme.accentColorName
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            // ------------------------------------------------ shape
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Layout & shape")
                subtitle: qsTr("Density, corners and card style")
                iconName: "dashboard"

                SettingRow {
                    divider: false
                    label: qsTr("Card style")
                    SegmentedControl {
                        model: [qsTr("Elevated"), qsTr("Outlined"), qsTr("Flat")]
                        currentIndex: Theme.cardStyle
                        onActivated: function(i) { Theme.setCardStyle(i, true) }
                    }
                }
                SettingRow {
                    label: qsTr("Density")
                    description: qsTr("Spacing between controls")
                    SegmentedControl {
                        model: [qsTr("Compact"), qsTr("Normal"), qsTr("Spacious")]
                        currentIndex: Theme.density
                        onActivated: function(i) { Theme.setDensity(i, true) }
                    }
                }
                SettingRow {
                    label: qsTr("Active indicator")
                    description: qsTr("How cards show that their feature is on")
                    SegmentedControl {
                        model: [qsTr("Bar"), qsTr("Glow")]
                        currentIndex: Theme.indicatorStyle
                        onActivated: function(i) { Theme.setIndicatorStyle(i, true) }
                    }
                }
                SliderRow {
                    label: qsTr("Corner radius")
                    from: 0
                    to: 24
                    stepSize: 1
                    buttonStep: 2
                    live: true
                    value: Theme.cornerRadius
                    format: function(v) { return Math.round(v) + " px" }
                    onCommitted: function(v) { Theme.setCornerRadius(v, true) }
                }
            }

            // ------------------------------------------------ readability
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                Layout.alignment: Qt.AlignTop
                title: qsTr("Readability")
                subtitle: qsTr("Sizes are tuned for reading in the headset")
                iconName: "eye"

                SliderRow {
                    divider: false
                    label: qsTr("Text size")
                    from: 0.85
                    to: 1.4
                    stepSize: 0.05
                    value: Theme.textScale
                    format: function(v) { return Math.round(v * 100) + "%" }
                    onCommitted: function(v) { Theme.setTextScale(v, true) }
                }
                SliderRow {
                    label: qsTr("Control size")
                    description: qsTr("Height of buttons, switches and rows")
                    from: 0.9
                    to: 1.3
                    stepSize: 0.05
                    value: Theme.elementScale
                    format: function(v) { return Math.round(v * 100) + "%" }
                    onCommitted: function(v) { Theme.setElementScale(v, true) }
                }
                SettingRow {
                    label: qsTr("Animations")
                    description: qsTr("Page transitions and fades. Turn off for a calmer interface.")
                    Toggle {
                        value: Theme.animationsEnabled
                        onUserToggled: function(on) { Theme.setAnimationsEnabled(on, true) }
                    }
                }
            }
        }

        // ------------------------------------------------ overlay
        Card {
            title: qsTr("Dashboard overlay")
            subtitle: Theme.overlayControlsAvailable
                      ? qsTr("Size and opacity of this panel in the SteamVR dashboard")
                      : qsTr("Available when Advanced Settings runs inside the SteamVR dashboard")
            iconName: "monitor"

            SliderRow {
                visible: Theme.overlayControlsAvailable
                divider: false
                label: qsTr("Panel width")
                description: qsTr("Physical width of the panel in the headset")
                from: 1.5
                to: 4.0
                stepSize: 0.1
                buttonStep: 0.1
                live: true
                value: Theme.overlayWidth
                format: function(v) { return Number(v).toFixed(1) + " m" }
                onCommitted: function(v) { Theme.setOverlayWidth(v, true) }
            }
            SliderRow {
                visible: Theme.overlayControlsAvailable
                label: qsTr("Panel opacity")
                description: qsTr("See your surroundings through the panel")
                from: 0.5
                to: 1.0
                stepSize: 0.05
                live: true
                value: Theme.overlayAlpha
                format: function(v) { return Math.round(v * 100) + "%" }
                onCommitted: function(v) { Theme.setOverlayAlpha(v, true) }
            }
            SettingRow {
                label: qsTr("Notifications")
                description: qsTr("Short messages after actions, disconnects and low batteries")
                Toggle {
                    value: Theme.notificationsEnabled
                    onUserToggled: function(on) { Theme.setNotificationsEnabled(on, true) }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            MyPushButton {
                text: qsTr("Restore default appearance")
                iconName: "restore"
                kind: "ghost"
                onClicked: root.confirm(qsTr("Restore default appearance?"),
                                        qsTr("Theme, accent, sizes and overlay settings go back to their defaults."),
                                        qsTr("Restore"), false,
                                        function() {
                                            Theme.resetAppearance()
                                            root.toast(qsTr("Default appearance restored"), 1)
                                        })
            }
        }
    }

    VideoPage {
        stackView: mainView
        embedded: true
    }
}
