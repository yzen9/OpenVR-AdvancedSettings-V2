import QtQuick
import QtQuick.Layouts
import ovras.advsettings
import "../common"

// Switch bound to a controller value. The binding survives user clicks:
// the click is reported through userToggled and the switch then follows the
// controller again, so it always shows the real state.
MyToggleButton {
    id: toggle
    property bool value: false
    signal userToggled(bool checked)

    Layout.rightMargin: 0
    checked: value
    onToggled: {
        var wanted = checked
        toggle.userToggled(wanted)
        checked = Qt.binding(function() { return toggle.value })
    }
}
