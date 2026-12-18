import QtQuick
import QtQuick.Layouts
import ovras.advsettings
import "../common"

// Setting with a slider below its label. The value shown follows the
// controller; changes are committed on release (and by the +/- buttons) so
// that dragging doesn't write the settings file dozens of times.
ColumnLayout {
    id: sliderRow
    property string label: ""
    property string description: ""
    property real value: 0
    property real from: 0
    property real to: 1
    property real stepSize: 0.05
    property real buttonStep: stepSize
    property bool divider: true
    // Live preview while dragging (e.g. theme metrics), commit happens anyway.
    property bool live: false
    property var format: function(v) { return Number(v).toFixed(2) }
    signal committed(real value)

    Layout.fillWidth: true
    spacing: 0

    function commit(v) {
        v = Math.max(from, Math.min(to, v))
        if (Math.abs(v - value) > 1e-6) {
            committed(v)
        }
        slider.value = Qt.binding(function() { return sliderRow.value })
    }

    SettingRow {
        divider: sliderRow.divider
        label: sliderRow.label
        description: sliderRow.description
        enabled: sliderRow.enabled
        MyText {
            text: sliderRow.format(slider.value)
            color: Theme.textStrong
            font.weight: Font.DemiBold
            Layout.preferredWidth: 72
            horizontalAlignment: Text.AlignRight
        }
    }
    RowLayout {
        Layout.fillWidth: true
        Layout.bottomMargin: 10
        spacing: 10
        MyPushButton {
            text: "−"
            Layout.preferredWidth: Theme.controlHeight
            onClicked: sliderRow.commit(sliderRow.value - sliderRow.buttonStep)
        }
        MySlider {
            id: slider
            Layout.fillWidth: true
            from: sliderRow.from
            to: sliderRow.to
            stepSize: sliderRow.stepSize
            value: sliderRow.value
            onMoved: if (sliderRow.live) sliderRow.committed(value)
            onPressedChanged: if (!pressed) sliderRow.commit(value)
        }
        MyPushButton {
            text: "+"
            Layout.preferredWidth: Theme.controlHeight
            onClicked: sliderRow.commit(sliderRow.value + sliderRow.buttonStep)
        }
    }
}
