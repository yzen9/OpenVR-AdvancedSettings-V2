import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import ovras.advsettings

// Top level V2 page: title, subtitle, optional sub-tabs and their bodies.
Rectangle {
    id: tabPage
    property string title: ""
    property string subtitle: ""
    property var tabs: []
    property int currentTab: 0
    // Items shown at the right of the title (status pills, buttons).
    property alias headerTrailing: trailing.data
    default property alias pages: stack.data

    color: "transparent"

    function showTab(index) {
        if (index >= 0 && index < stack.count) {
            currentTab = index
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Opaque header drawn above the scrolling body, so nothing scrolled
        // can ever show through it.
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: headerColumn.implicitHeight
            z: 2
            color: Theme.background
            implicitHeight: headerColumn.implicitHeight

            ColumnLayout {
                id: headerColumn
                anchors.left: parent.left
                anchors.right: parent.right
                spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: Theme.pageMargin
            Layout.rightMargin: Theme.pageMargin
            Layout.topMargin: Theme.pageMargin - 6
            spacing: 16

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                Text {
                    text: tabPage.title
                    color: Theme.textStrong
                    font.pointSize: Theme.fontHeadline
                    font.weight: Font.Bold
                }
                Text {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: tabPage.subtitle
                    color: Theme.textMuted
                    font.pointSize: Theme.fontBody - 1
                    elide: Text.ElideRight
                }
            }
            RowLayout {
                id: trailing
                spacing: 10
            }
        }

        SegmentedControl {
            visible: tabPage.tabs.length > 1
            Layout.leftMargin: Theme.pageMargin
            Layout.topMargin: 18
            model: tabPage.tabs
            currentIndex: tabPage.currentTab
            onActivated: function(index) { tabPage.currentTab = index }
        }
        Item { Layout.preferredHeight: 18 }
            }
        }

        StackLayout {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabPage.currentTab
            onCurrentIndexChanged: fadeIn.restart()

            NumberAnimation {
                id: fadeIn
                target: stack
                property: "opacity"
                from: 0.0
                to: 1.0
                duration: Theme.durationNormal
                easing.type: Easing.OutCubic
            }
        }
    }
}
