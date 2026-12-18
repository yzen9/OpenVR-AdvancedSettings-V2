import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// V2 card: groups related settings under an optional header. The accent
// indicator marks cards whose feature is currently active.
Item {
    id: card
    property string title: ""
    property string subtitle: ""
    property string iconName: ""
    property bool active: false
    property real padding: Theme.cardPadding
    property real contentSpacing: 0
    property color fillColor: Theme.card
    // Items shown at the right of the header (buttons, pills).
    property alias headerTrailing: trailingRow.data
    default property alias content: body.data

    Layout.fillWidth: true
    implicitWidth: 320
    implicitHeight: column.implicitHeight + padding * 2

    // Elevated style: a soft offset layer instead of a blur, free to draw.
    Rectangle {
        visible: Theme.cardStyle === 0 && Theme.shadow.a > 0
        anchors.fill: panel
        anchors.topMargin: 3
        anchors.bottomMargin: -3
        radius: panel.radius
        color: Theme.shadow
    }

    Rectangle {
        id: panel
        anchors.fill: parent
        radius: Theme.radius
        color: card.fillColor
        border.width: Theme.cardStyle === 2 ? 0 : 1
        border.color: card.active && Theme.indicatorStyle === 1
                      ? Theme.withAlpha(Theme.accent, 0.55) : Theme.cardBorder
        Behavior on border.color { ColorAnimation { duration: Theme.durationNormal } }
    }

    // Accent bar indicator.
    Rectangle {
        visible: card.active && Theme.indicatorStyle === 0
        x: 0
        y: card.padding
        width: 3
        height: Math.min(44, card.height - card.padding * 2)
        radius: 1.5
        color: Theme.accent
    }

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: card.padding
        spacing: Theme.spacing

        RowLayout {
            id: header
            visible: card.title.length > 0 || trailingRow.children.length > 0
            Layout.fillWidth: true
            spacing: 14

            Rectangle {
                visible: card.iconName.length > 0
                Layout.preferredWidth: 40
                Layout.preferredHeight: 40
                Layout.alignment: Qt.AlignTop
                radius: Theme.radiusSmall
                color: card.active ? Theme.accentSoft : Theme.withAlpha(Theme.icon, 0.07)
                Icon {
                    anchors.centerIn: parent
                    name: card.iconName
                    size: 22
                    color: card.active ? Theme.accent : Theme.textSecondary
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: card.title
                    visible: text.length > 0
                    color: Theme.textStrong
                    font.pointSize: Theme.fontSubtitle
                    font.weight: Font.DemiBold
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    text: card.subtitle
                    visible: text.length > 0
                    color: Theme.textMuted
                    font.pointSize: Theme.fontCaption
                    wrapMode: Text.WordWrap
                }
            }

            RowLayout {
                id: trailingRow
                spacing: 8
                Layout.alignment: Qt.AlignVCenter
            }
        }

        ColumnLayout {
            id: body
            Layout.fillWidth: true
            spacing: card.contentSpacing
        }
    }
}
