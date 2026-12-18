import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings
import "../common"
import ".."

// Global profiles: one click applies rendering, refresh rate, appearance,
// chaperone and locomotion settings, plus links to the per-tab profiles.
TabPage {
    id: profilesTab
    title: qsTr("Profiles")
    subtitle: qsTr("Switch your whole setup at once: gaming, simulation, social VR…")

    property string selectedId: ProfilesTabController.activeProfileId.length > 0
                                ? ProfilesTabController.activeProfileId : "builtin-gaming"
    // Re-evaluated whenever the profile list changes.
    readonly property var selected: {
        var list = ProfilesTabController.profiles
        for (var i = 0; i < list.length; ++i)
            if (list[i].id === selectedId) return list[i]
        return list.length > 0 ? list[0] : ({})
    }
    property bool creating: false
    // Bumped when the page is shown so linked profile names are re-read.
    property int linkRevision: 0

    onVisibleChanged: if (visible) {
        linkRevision++
        ProfilesTabController.refreshImportableFiles()
    }


    headerTrailing: [
        MyPushButton {
            text: qsTr("New profile")
            iconName: "plus"
            kind: "primary"
            onClicked: profilesTab.creating = !profilesTab.creating
        }
    ]

    readonly property var categories: [
        { id: "gaming", name: qsTr("Gaming"), icon: "controller" },
        { id: "simulation", name: qsTr("Simulation"), icon: "monitor" },
        { id: "social", name: qsTr("Social VR"), icon: "globe" },
        { id: "general", name: qsTr("General"), icon: "settings" },
        { id: "custom", name: qsTr("Custom"), icon: "edit" }
    ]

    function categoryInfo(id) {
        for (var i = 0; i < categories.length; ++i)
            if (categories[i].id === id) return categories[i]
        return categories[categories.length - 1]
    }

    function sectionName(id) {
        var list = ProfilesTabController.sections
        for (var i = 0; i < list.length; ++i)
            if (list[i].id === id) return list[i].name
        return id
    }

    function summary(profile) {
        if (!profile || !profile.settings) return []
        var out = []
        for (var key in profile.settings) {
            var count = Object.keys(profile.settings[key]).length
            if (count > 0) out.push({ name: sectionName(key), count: count })
        }
        return out
    }

    function linkNames(key) {
        void linkRevision // re-evaluated when the page is shown
        var names = [qsTr("Not linked")]
        var i, n
        if (key === "videoProfile") {
            n = VideoTabController.getVideoProfileCount()
            for (i = 0; i < n; ++i) names.push(VideoTabController.getVideoProfileName(i))
        } else if (key === "chaperoneProfile") {
            n = ChaperoneTabController.getChaperoneProfileCount()
            for (i = 0; i < n; ++i) names.push(ChaperoneTabController.getChaperoneProfileName(i))
        } else {
            n = AudioTabController.getAudioProfileCount()
            for (i = 0; i < n; ++i) names.push(AudioTabController.getAudioProfileName(i))
        }
        return names
    }

    ScrollPage {
        // ------------------------------------------------ create
        Card {
            id: createCard
            visible: profilesTab.creating
            title: qsTr("New profile from current settings")
            subtitle: qsTr("Choose what the profile remembers. You can update it later.")
            iconName: "plus"
            active: true

            property string category: "custom"
            property var chosenSections: ["performance", "display", "chaperone"]

            SettingRow {
                divider: false
                label: qsTr("Name")
                MyTextField {
                    id: newName
                    keyBoardUID: 2010
                    Layout.preferredWidth: 320
                    placeholderText: qsTr("My profile")
                }
            }
            SettingRow {
                label: qsTr("Description")
                MyTextField {
                    id: newDescription
                    keyBoardUID: 2011
                    Layout.preferredWidth: 320
                    placeholderText: qsTr("Optional")
                }
            }
            SettingRow {
                label: qsTr("Category")
                Repeater {
                    model: profilesTab.categories
                    delegate: Chip {
                        required property var modelData
                        text: modelData.name
                        iconName: modelData.icon
                        selected: createCard.category === modelData.id
                        onClicked: createCard.category = modelData.id
                    }
                }
            }
            Text {
                Layout.topMargin: 10
                text: qsTr("Include")
                color: Theme.textSecondary
                font.pointSize: Theme.fontCaption
                font.weight: Font.DemiBold
            }
            Flow {
                Layout.fillWidth: true
                Layout.topMargin: 6
                spacing: 8
                Repeater {
                    model: ProfilesTabController.sections
                    delegate: Chip {
                        required property var modelData
                        text: modelData.name
                        iconName: createCard.chosenSections.indexOf(modelData.id) >= 0 ? "check" : ""
                        selected: createCard.chosenSections.indexOf(modelData.id) >= 0
                        onClicked: {
                            var list = createCard.chosenSections.slice()
                            var i = list.indexOf(modelData.id)
                            if (i >= 0) list.splice(i, 1); else list.push(modelData.id)
                            createCard.chosenSections = list
                        }
                    }
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 14
                spacing: 10
                Item { Layout.fillWidth: true }
                MyPushButton {
                    text: qsTr("Cancel")
                    kind: "ghost"
                    onClicked: profilesTab.creating = false
                }
                MyPushButton {
                    text: qsTr("Create profile")
                    kind: "primary"
                    iconName: "check"
                    enabled: newName.text.trim().length > 0 && createCard.chosenSections.length > 0
                    onClicked: {
                        var id = ProfilesTabController.createProfile(newName.text, newDescription.text,
                                                                     createCard.category, createCard.chosenSections)
                        if (id.length > 0) {
                            profilesTab.selectedId = id
                            profilesTab.creating = false
                            newName.text = ""
                            newDescription.text = ""
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing

            // ------------------------------------------------ list
            Card {
                Layout.fillWidth: true
                Layout.preferredWidth: 5
                Layout.alignment: Qt.AlignTop
                title: qsTr("Your profiles")
                subtitle: ProfilesTabController.profiles.length === 1 ? qsTr("1 profile")
                          : qsTr("%1 profiles").arg(ProfilesTabController.profiles.length)
                iconName: "profiles"

                Repeater {
                    model: ProfilesTabController.profiles
                    delegate: Button {
                        id: profileEntry
                        required property var modelData
                        readonly property bool isSelected: profilesTab.selectedId === modelData.id
                        readonly property bool isActive: ProfilesTabController.activeProfileId === modelData.id
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        implicitHeight: entryRow.implicitHeight + 20
                        hoverEnabled: true
                        padding: 10
                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: profileEntry.isSelected ? Theme.controlHover
                                 : profileEntry.hovered ? Theme.hover : "transparent"
                            border.width: profileEntry.visualFocus ? 2 : 0
                            border.color: Theme.accent
                        }
                        contentItem: RowLayout {
                            id: entryRow
                            spacing: 12
                            Icon {
                                Layout.alignment: Qt.AlignTop
                                Layout.topMargin: 2
                                name: profilesTab.categoryInfo(profileEntry.modelData.category).icon
                                size: 18
                                color: profileEntry.isSelected ? Theme.textStrong : Theme.icon
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Text {
                                    Layout.fillWidth: true
                                    text: profileEntry.modelData.name
                                    color: Theme.textStrong
                                    font.pointSize: Theme.fontBody
                                    font.weight: profileEntry.isSelected ? Font.DemiBold : Font.Normal
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: profileEntry.modelData.builtin
                                          ? qsTr("Built-in · %1").arg(profilesTab.categoryInfo(profileEntry.modelData.category).name)
                                          : profilesTab.categoryInfo(profileEntry.modelData.category).name
                                    color: Theme.textMuted
                                    font.pointSize: Theme.fontCaption
                                    elide: Text.ElideRight
                                }
                            }
                            StatusPill {
                                visible: profileEntry.isActive
                                compact: true
                                status: "ok"
                                text: qsTr("Active")
                            }
                        }
                        onClicked: {
                            OverlayController.playActivationSound()
                            profilesTab.selectedId = modelData.id
                        }
                    }
                }
            }

            // ------------------------------------------------ details
            Card {
                id: detailCard
                Layout.fillWidth: true
                Layout.preferredWidth: 7
                Layout.alignment: Qt.AlignTop
                readonly property var p: profilesTab.selected
                readonly property bool editable: p && p.id !== undefined && !p.builtin
                property bool renaming: false
                title: p && p.name ? p.name : ""
                subtitle: p && p.description ? p.description : ""
                iconName: p && p.category ? profilesTab.categoryInfo(p.category).icon : "profiles"
                active: p && ProfilesTabController.activeProfileId === p.id

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    MyPushButton {
                        text: detailCard.active ? qsTr("Apply again") : qsTr("Apply profile")
                        kind: "primary"
                        iconName: "play"
                        onClicked: ProfilesTabController.applyProfile(detailCard.p.id)
                    }
                    MyPushButton {
                        text: qsTr("Duplicate")
                        iconName: "copy"
                        onClicked: {
                            var id = ProfilesTabController.duplicateProfile(detailCard.p.id)
                            if (id.length > 0) profilesTab.selectedId = id
                        }
                    }
                    MyPushButton {
                        text: qsTr("Export")
                        iconName: "export"
                        onClicked: ProfilesTabController.exportProfile(detailCard.p.id)
                    }
                    Item { Layout.fillWidth: true }
                    MyPushButton {
                        visible: detailCard.editable
                        text: ""
                        iconName: "trash"
                        kind: "danger"
                        Layout.preferredWidth: Theme.controlHeight
                        onClicked: root.confirm(qsTr("Delete “%1”?").arg(detailCard.p.name),
                                                qsTr("The profile is removed. Settings already applied stay as they are."),
                                                qsTr("Delete"), true,
                                                function() {
                                                    if (ProfilesTabController.deleteProfile(detailCard.p.id))
                                                        profilesTab.selectedId = "builtin-gaming"
                                                })
                    }
                }

                Banner {
                    visible: detailCard.p && detailCard.p.builtin === true
                    Layout.topMargin: 12
                    tone: "info"
                    text: qsTr("Built-in profiles can't be changed. Duplicate this one to make your own version.")
                }

                Text {
                    Layout.topMargin: 16
                    text: qsTr("Applies")
                    color: Theme.textSecondary
                    font.pointSize: Theme.fontCaption
                    font.weight: Font.DemiBold
                }
                Repeater {
                    model: profilesTab.summary(detailCard.p)
                    delegate: SettingRow {
                        required property var modelData
                        required property int index
                        divider: index > 0
                        label: modelData.name
                        Text {
                            text: modelData.count === 1 ? qsTr("1 setting") : qsTr("%1 settings").arg(modelData.count)
                            color: Theme.textMuted
                            font.pointSize: Theme.fontCaption
                        }
                    }
                }

                // Edit block, user profiles only.
                ColumnLayout {
                    visible: detailCard.editable
                    Layout.fillWidth: true
                    Layout.topMargin: 12
                    spacing: 0

                    Text {
                        text: qsTr("Edit")
                        color: Theme.textSecondary
                        font.pointSize: Theme.fontCaption
                        font.weight: Font.DemiBold
                    }
                    SettingRow {
                        divider: false
                        label: qsTr("Update from current settings")
                        description: qsTr("Saves what is set right now into the sections this profile already contains")
                        MyPushButton {
                            text: qsTr("Update")
                            iconName: "refresh"
                            onClicked: root.confirm(qsTr("Update “%1”?").arg(detailCard.p.name),
                                                    qsTr("The stored values are replaced by the current settings."),
                                                    qsTr("Update"), false,
                                                    function() {
                                                        var secs = Object.keys(detailCard.p.settings || {})
                                                        ProfilesTabController.updateProfileFromCurrent(detailCard.p.id, secs)
                                                    })
                        }
                    }
                    SettingRow {
                        label: qsTr("Name and description")
                        MyPushButton {
                            text: detailCard.renaming ? qsTr("Close") : qsTr("Rename")
                            iconName: detailCard.renaming ? "close" : "edit"
                            onClicked: {
                                renameField.text = detailCard.p.name
                                descriptionField.text = detailCard.p.description || ""
                                detailCard.renaming = !detailCard.renaming
                            }
                        }
                    }
                    RowLayout {
                        visible: detailCard.renaming
                        Layout.fillWidth: true
                        Layout.bottomMargin: 8
                        spacing: 10
                        MyTextField {
                            id: renameField
                            keyBoardUID: 2012
                            Layout.fillWidth: true
                            placeholderText: qsTr("Name")
                        }
                        MyTextField {
                            id: descriptionField
                            keyBoardUID: 2013
                            Layout.fillWidth: true
                            placeholderText: qsTr("Description")
                        }
                        MyPushButton {
                            text: qsTr("Save")
                            kind: "primary"
                            enabled: renameField.text.trim().length > 0
                            onClicked: {
                                if (ProfilesTabController.renameProfile(detailCard.p.id, renameField.text, descriptionField.text))
                                    detailCard.renaming = false
                            }
                        }
                    }

                    Repeater {
                        model: [
                            { key: "videoProfile", label: qsTr("Video profile"), icon: "visuals" },
                            { key: "chaperoneProfile", label: qsTr("Chaperone profile"), icon: "playspace" },
                            { key: "audioProfile", label: qsTr("Audio profile"), icon: "audio" }
                        ]
                        delegate: SettingRow {
                            required property var modelData
                            iconName: modelData.icon
                            label: modelData.label
                            description: qsTr("Also applied with this profile")
                            MyComboBox {
                                id: linkCombo
                                Layout.preferredWidth: 220
                                readonly property var names: profilesTab.linkNames(modelData.key)
                                readonly property string linked: detailCard.p && detailCard.p.settings && detailCard.p.settings.links
                                                                 ? (detailCard.p.settings.links[modelData.key] || "") : ""
                                model: names
                                currentIndex: Math.max(0, names.indexOf(linked))
                                onActivated: function(i) {
                                    ProfilesTabController.setProfileLink(detailCard.p.id, modelData.key,
                                                                         i === 0 ? "" : names[i])
                                }
                            }
                        }
                    }
                }
            }
        }

        // ------------------------------------------------ import
        Card {
            title: qsTr("Import and share")
            subtitle: qsTr("Exported profiles are saved in %1").arg(ProfilesTabController.exchangeFolder)
            iconName: "import"
            headerTrailing: [
                MyPushButton {
                    text: qsTr("Refresh")
                    iconName: "refresh"
                    kind: "ghost"
                    onClicked: ProfilesTabController.refreshImportableFiles()
                },
                MyPushButton {
                    text: qsTr("Open folder")
                    iconName: "folder"
                    onClicked: ProfilesTabController.openExchangeFolder()
                }
            ]
            Repeater {
                model: ProfilesTabController.importableFiles
                delegate: SettingRow {
                    required property var modelData
                    required property int index
                    divider: index > 0
                    iconName: "profiles"
                    label: modelData.name
                    description: modelData.date
                    MyPushButton {
                        text: qsTr("Import")
                        iconName: "import"
                        onClicked: ProfilesTabController.importProfile(modelData.fileName)
                    }
                }
            }
            // Empty state: an inset area separated from the header.
            Rectangle {
                visible: ProfilesTabController.importableFiles.length === 0
                Layout.fillWidth: true
                Layout.topMargin: 12
                implicitHeight: emptyImport.implicitHeight + 40
                radius: Theme.radiusSmall
                color: "transparent"
                border.width: 1
                border.color: Theme.divider
                ColumnLayout {
                    id: emptyImport
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 20
                    anchors.rightMargin: 20
                    spacing: 6
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("No profiles to import")
                        color: Theme.textStrong
                        font.pointSize: Theme.fontBody
                        font.weight: Font.Medium
                    }
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Put .ovrasprofile.json files received from others in this folder, then select Refresh.")
                        color: Theme.textSecondary
                        font.pointSize: Theme.fontBody - 1
                        lineHeight: 1.2
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
