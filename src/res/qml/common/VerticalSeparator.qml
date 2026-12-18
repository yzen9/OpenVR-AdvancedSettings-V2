import QtQuick 2.7
import QtQuick.Controls.Basic
import QtQuick.Layouts 1.3
import ovras.advsettings 1.0
// Necessary for the project specific Components.
import ".."

// Insert inside a RowLayout to separate settings sharing a row.
// Thin theme divider between settings sharing a row.
Rectangle {
    color: Theme.divider
    width: 1
    Layout.preferredWidth: 1
    Layout.fillHeight: true
    // Extend through the row's 4px gaps so it meets the LineSeparators.
    Layout.topMargin: -4
    Layout.bottomMargin: -4
}
