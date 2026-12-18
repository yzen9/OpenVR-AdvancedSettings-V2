import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
// Necessary for the project specific Components.
import ".."

// Insert inside a ColumnLayout containing this and a RowLayout
// to neatly separate header and buttons.
// Thin theme divider between setting rows.
Rectangle {
    color: Theme.divider
    height: 1
    Layout.fillWidth: true
    Layout.leftMargin: 0
    Layout.rightMargin: 0
    Layout.bottomMargin: 4
    Layout.topMargin: 4
}
