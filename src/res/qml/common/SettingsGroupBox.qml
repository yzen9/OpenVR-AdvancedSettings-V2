import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0

// Steam style settings section: bold section title above a flat panel.
GroupBox {
    id: settingsGroupBox
    Layout.fillWidth: true

    // Height of each setting row, set by the page so every row on it matches.
    // -1 leaves rows at their implicit height.
    property real rowHeight: -1

    // With fixed rows the panel edge acts like a LineSeparator, so the first and
    // last rows get the same 4px gap as rows between separators.
    readonly property real edgePadding: rowHeight >= 0 ? 8 : 16

    padding: Theme.cardPadding
    topPadding: (title.length > 0 ? groupBoxLabel.implicitHeight + 14 : 0) + edgePadding
    bottomPadding: edgePadding

    label: MyText {
        id: groupBoxLabel
        x: settingsGroupBox.leftPadding
        y: settingsGroupBox.edgePadding + 6
        width: settingsGroupBox.width - settingsGroupBox.leftPadding * 2
        text: settingsGroupBox.title
        visible: settingsGroupBox.title.length > 0
        font.pointSize: Theme.fontSubtitle
        font.weight: Font.DemiBold
        color: Theme.textStrong
        elide: Text.ElideRight
    }

    // Same look as the V2 Card: the title sits inside the panel.
    background: Item {
        Rectangle {
            visible: Theme.cardStyle === 0 && Theme.shadow.a > 0
            anchors.fill: parent
            anchors.topMargin: 3
            anchors.bottomMargin: -3
            radius: Theme.radius
            color: Theme.shadow
        }
        Rectangle {
            anchors.fill: parent
            color: Theme.card
            radius: Theme.radius
            border.width: Theme.cardStyle === 2 ? 0 : 1
            border.color: Theme.cardBorder
        }
    }
}
