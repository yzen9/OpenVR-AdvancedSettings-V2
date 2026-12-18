import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.2
import QtQuick.Templates as T
import ovras.advsettings
import "." // QTBUG-34418, singletons require explicit import to load qmldir file
// Needed for OverlayController in the default folder.
import ".."

Rectangle {
    id: stackViewPage
    color: embedded ? "transparent" : Theme.background

    // Embedded pages live inside a V2 tab: the tab draws the title, so the
    // page only shows its content (and the back button when pushed).
    property bool embedded: false

    // Template type so it accepts the StackView of any style (mainwidget uses Material).
    property T.StackView stackView

    property string headerText: qsTr("Header Title")

    // Top level pages are reached from the sidebar, only sub pages need a back button.
    property bool headerShowBackButton: stackView ? stackView.depth > 1 : false

    property Item header: ColumnLayout {
        visible: !stackViewPage.embedded || headerShowBackButton
        RowLayout {
            spacing: 12
            Button {
                id: headerBackButton
                Layout.preferredHeight: 40
                Layout.preferredWidth: 40
                hoverEnabled: true
                enabled: headerShowBackButton
                visible: headerShowBackButton
                contentItem: Image {
                    source: "qrc:/qt/qml/AdvancedSettings/img/common/backarrow.svg"
                    sourceSize.width: 40
                    sourceSize.height: 40
                    anchors.fill: parent
                }
                 background: Rectangle {
                     opacity: parent.down ? 1.0 : ((parent.activeFocus || parent.hovered) ? 0.7 : 0.0)
                     color: Theme.controlHover
                     radius: 20
                     anchors.fill: parent
                 }
                onHoveredChanged: {
                    if (hovered && !(Window.activeFocusItem && Window.activeFocusItem.keyBoardUID !== undefined)) {
                        forceActiveFocus()
                    } else {
                        focus = false
                    }
                }
                onClicked: {
					OverlayController.playFocusChangedSound()
                    stackView.pop()
                }
            }
            MyText {
                id: headerTitle
                text: headerText
                font.pointSize: Theme.fontHeadline
                font.bold: true
                color: Theme.textStrong
            }
        }
    }

    property Item content: Frame {
        MyText {
            text: qsTr("Content")
        }
    }

    ColumnLayout {
        id: mainLayout
        spacing: 12
        anchors.fill: parent
    }

    // Content scrolls vertically when it is taller than the page.
    Flickable {
        id: contentFlickable
        Layout.fillHeight: true
        Layout.fillWidth: true
        Layout.topMargin: 4
        Layout.bottomMargin: 24
        clip: true
        contentWidth: width - leftMargin - rightMargin
        flickableDirection: Flickable.VerticalFlick
        contentHeight: Math.max(height, content.implicitHeight)
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        leftMargin: stackViewPage.embedded ? Theme.pageMargin : 28
        rightMargin: stackViewPage.embedded ? Theme.pageMargin : 28

        ScrollBar.vertical: ScrollBar {
            policy: contentFlickable.interactive ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
            contentItem: Rectangle {
                implicitWidth: 6
                radius: 3
                color: parent.pressed ? Theme.textMuted : Theme.withAlpha(Theme.textMuted, 0.45)
            }
        }
    }

    Component.onCompleted: {
        header.parent = mainLayout
        header.Layout.leftMargin = embedded ? Theme.pageMargin : 28
        header.Layout.topMargin = embedded ? 0 : 22
        header.Layout.rightMargin = 28
        contentFlickable.parent = mainLayout
        content.parent = contentFlickable.contentItem
        content.width = Qt.binding(function() { return contentFlickable.width - contentFlickable.leftMargin - contentFlickable.rightMargin })
        content.height = Qt.binding(function() { return contentFlickable.contentHeight })
    }
    Connections {
    target: OverlayController 
    }
}
