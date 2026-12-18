import QtQuick
import QtQuick.Layouts
import ovras.advsettings

// Panel grouping related settings or readings under a short heading.
// Kept plain on purpose: a surface, a hairline border and the content.
Item {
    id: card
    property string title: ""
    property string subtitle: ""
    // Kept for callers; headings carry no icon in the V2 design system.
    property string iconName: ""
    // Kept for callers; panels don't advertise state with decoration.
    property bool active: false
    property real padding: Theme.cardPadding
    property real contentSpacing: 0
    property color fillColor: Theme.card
    // Items shown at the right of the heading (buttons).
    property alias headerTrailing: trailingRow.data
    default property alias content: body.data

    Layout.fillWidth: true
    implicitWidth: 320
    implicitHeight: column.implicitHeight + padding * 2

    Rectangle {
        anchors.fill: parent
        radius: Theme.radius
        color: card.fillColor
        border.width: Theme.cardBorder.a > 0 ? 1 : 0
        border.color: Theme.cardBorder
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
            spacing: 12

            ColumnLayout {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                spacing: 3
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
