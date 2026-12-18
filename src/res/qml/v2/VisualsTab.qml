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
    title: qsTr("Visuals")
    subtitle: qsTr("Customize this overlay and adjust the headset image")
    tabs: [qsTr("Interface"), qsTr("Headset display")]

    readonly property var themeModes: [
        { mode: 0, name: qsTr("Dark"), note: qsTr("Default"), bg: "#14171c", card: "#1d2128", text: "#e6e9ee" },
        { mode: 1, name: qsTr("Light"), note: qsTr("Bright rooms"), bg: "#eceff3", card: "#ffffff", text: "#1b2029" },
        { mode: 2, name: qsTr("AMOLED"), note: qsTr("True black for OLED"), bg: "#000000", card: "#0b0c0e", text: "#eef0f3" }
    ]
    readonly property var tints: [
        { name: qsTr("Graphite"), color: "#5b7290" },
        { name: qsTr("Slate"), color: "#3a6fd8" },
        { name: qsTr("Neutral"), color: "#808080" }
    ]

    ScrollPage {
        // ------------------------------------------------ theme
        Card {
            title: qsTr("Theme")
            subtitle: qsTr("Applies to this window and to the panel in the headset")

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
                        hoverEnabled: true
                        padding: 10
                        Accessible.name: modelData.name
                        background: Rectangle {
                            radius: Theme.radius
                            color: themeButton.hovered && !themeButton.selected ? Theme.controlHover : "transparent"
                            border.width: themeButton.selected ? 2 : 1
                            border.color: themeButton.selected ? Theme.accent
                                        : themeButton.visualFocus ? Theme.accent : Theme.cardBorder
                        }
                        contentItem: ColumnLayout {
                            spacing: 10
                            // Miniature of the theme: page, panel, two text lines and a switch.
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 64
                                radius: Theme.radiusSmall
                                color: themeButton.modelData.bg
                                border.width: 1
                                border.color: Theme.cardBorder
                                Rectangle {
                                    x: 10; y: 10
                                    width: parent.width - 20
                                    height: parent.height - 20
                                    radius: Math.max(2, Theme.radiusSmall - 2)
                                    color: themeButton.modelData.card
                                    Rectangle { x: 10; y: 11; width: 64; height: 5; radius: 1; color: themeButton.modelData.text }
                                    Rectangle { x: 10; y: 22; width: 40; height: 5; radius: 1; color: themeButton.modelData.text; opacity: 0.45 }
                                    Rectangle {
                                        anchors.right: parent.right
                                        anchors.rightMargin: 10
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 22; height: 12; radius: 6
                                        color: Theme.accent
                                    }
                                }
                            }
                            RowLayout {
                                spacing: 10
                                // Radio mark: the selection state is readable without color.
                                Rectangle {
                                    Layout.preferredWidth: 18
                                    Layout.preferredHeight: 18
                                    radius: 9
                                    color: "transparent"
                                    border.width: themeButton.selected ? 5 : 1.5
                                    border.color: themeButton.selected ? Theme.accent : Theme.textMuted
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 0
                                    Text {
                                        text: themeButton.modelData.name
                                        color: Theme.textStrong
                                        font.pointSize: Theme.fontBody
                                        font.weight: themeButton.selected ? Font.DemiBold : Font.Normal
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: themeButton.modelData.note
                                        color: Theme.textMuted
                                        font.pointSize: Theme.fontCaption
                                        elide: Text.ElideRight
                                    }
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
                description: qsTr("Slight color cast of backgrounds and panels")
                SegmentedControl {
                    model: visuals.tints.map(function(t) { return t.name })
                    currentIndex: Theme.surfaceTint
                    onActivated: function(i) { Theme.setSurfaceTint(i, true) }
                }
            }
        }

        // ------------------------------------------------ accent
        Card {
            title: qsTr("Accent color")
            subtitle: qsTr("Marks selections, switches that are on, sliders and focus")

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: Theme.accentPresets()
                    delegate: Button {
                        id: swatchButton
                        required property string modelData
                        readonly property bool selected: Theme.accentColorName.toLowerCase() === modelData.toLowerCase()
                        implicitWidth: 44
                        implicitHeight: 44
                        hoverEnabled: true
                        Accessible.name: modelData
                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: "transparent"
                            border.width: swatchButton.selected || swatchButton.visualFocus ? 2 : (swatchButton.hovered ? 1 : 0)
                            border.color: swatchButton.selected ? Theme.textStrong : Theme.textMuted
                            Rectangle {
                                anchors.fill: parent
                                anchors.margins: 5
                                radius: Math.max(2, Theme.radiusSmall - 3)
                                color: swatchButton.modelData
                            }
                        }
                        contentItem: Item {
                            Icon {
                                anchors.centerIn: parent
                                visible: swatchButton.selected
                                name: "check"
                                size: 18
                                color: "#ffffff"
                            }
                        }
                        onClicked: {
                            OverlayController.playActivationSound()
                            Theme.setAccentColorName(modelData, true)
                        }
                    }
                }
                Item { Layout.fillWidth: true }
            }

            SettingRow {
                Layout.topMargin: 8
                label: qsTr("Custom color")
                description: qsTr("Six-digit hex code, for example #3b8eea")
                Rectangle {
                    Layout.preferredWidth: 24
                    Layout.preferredHeight: 24
                    radius: Theme.radiusSmall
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
                title: qsTr("Layout")
                subtitle: qsTr("Density, corners and card style")

                SettingRow {
                    divider: false
                    label: qsTr("Card style")
                    SegmentedControl {
                        model: [qsTr("Panel"), qsTr("Outlined"), qsTr("Flat")]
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
                SliderRow {
                    label: qsTr("Corner radius")
                    from: 0
                    to: 12
                    stepSize: 1
                    buttonStep: 1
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
                kind: "secondary"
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
