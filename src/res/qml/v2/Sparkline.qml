import QtQuick
import ovras.advsettings

// Frame time history in milliseconds: GPU and CPU series against the frame
// budget, with a labelled vertical scale and time axis. Repaints only when
// its data changes, never on a timer.
Item {
    id: chart
    property var series: []        // primary values (ms), oldest first
    property var secondary: []     // optional second series (ms)
    property real budget: 0        // ms, dashed reference line
    property color color: Theme.accent
    property color secondaryColor: Theme.textSecondary
    property int capacity: 90
    // Seconds covered by a full chart (capacity × sample interval).
    property real spanSeconds: 45

    readonly property real axisWidth: 46
    readonly property real axisHeight: 22

    // Scale: a round step so that 3 to 5 gridlines cover the data and budget.
    readonly property real scaleTop: {
        var m = budget > 0 ? budget * 1.2 : 1
        for (var i = 0; i < series.length; ++i) m = Math.max(m, series[i])
        for (var j = 0; j < secondary.length; ++j) m = Math.max(m, secondary[j])
        return Math.ceil(m / step) * step
    }
    readonly property real step: {
        var m = budget > 0 ? budget * 1.2 : 1
        for (var i = 0; i < series.length; ++i) m = Math.max(m, series[i])
        for (var j = 0; j < secondary.length; ++j) m = Math.max(m, secondary[j])
        var steps = [1, 2, 2.5, 5, 10, 20, 25, 50, 100]
        for (var k = 0; k < steps.length; ++k) {
            if (m / steps[k] <= 5) return steps[k]
        }
        return 200
    }
    readonly property var ticks: {
        var out = []
        for (var v = 0; v <= scaleTop + 1e-6; v += step) out.push(v)
        return out
    }

    implicitHeight: 150

    function yFor(v) {
        return plot.height - (v / scaleTop) * plot.height
    }

    // Scale labels
    Repeater {
        model: chart.ticks
        delegate: Text {
            required property real modelData
            x: 0
            width: chart.axisWidth - 8
            y: plot.y + chart.yFor(modelData) - height / 2
            horizontalAlignment: Text.AlignRight
            text: modelData + " ms"
            color: Theme.textMuted
            font.pointSize: Theme.fontCaption - 1
            font.features: { "tnum": 1 }
        }
    }
    Text {
        x: plot.x
        anchors.bottom: parent.bottom
        text: qsTr("%1 s ago").arg(Math.round(chart.spanSeconds))
        color: Theme.textMuted
        font.pointSize: Theme.fontCaption - 1
    }
    Text {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        text: qsTr("now")
        color: Theme.textMuted
        font.pointSize: Theme.fontCaption - 1
    }

    Canvas {
        id: plot
        x: chart.axisWidth
        y: 6
        width: chart.width - chart.axisWidth
        height: chart.height - chart.axisHeight - 6
        renderStrategy: Canvas.Cooperative

        Connections {
            target: chart
            function onSeriesChanged() { plot.requestPaint() }
            function onSecondaryChanged() { plot.requestPaint() }
            function onBudgetChanged() { plot.requestPaint() }
            function onScaleTopChanged() { plot.requestPaint() }
        }
        Connections {
            target: Theme
            function onPaletteChanged() { plot.requestPaint() }
        }
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        function drawSeries(ctx, data, stroke, lineWidth) {
            if (data.length < 2) return
            var stepX = width / (chart.capacity - 1)
            var offset = (chart.capacity - data.length) * stepX
            ctx.beginPath()
            for (var i = 0; i < data.length; ++i) {
                var x = offset + i * stepX
                var y = chart.yFor(Math.min(data[i], chart.scaleTop))
                if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y)
            }
            ctx.lineWidth = lineWidth
            ctx.strokeStyle = stroke
            ctx.lineJoin = "round"
            ctx.stroke()
        }

        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()
            ctx.strokeStyle = Theme.divider
            ctx.lineWidth = 1
            for (var t = 0; t < chart.ticks.length; ++t) {
                var gy = Math.round(chart.yFor(chart.ticks[t])) + 0.5
                ctx.beginPath(); ctx.moveTo(0, gy); ctx.lineTo(width, gy); ctx.stroke()
            }
            if (chart.budget > 0) {
                var by = Math.round(chart.yFor(chart.budget)) + 0.5
                ctx.strokeStyle = Theme.warning
                ctx.lineWidth = 1
                ctx.setLineDash([4, 4])
                ctx.beginPath(); ctx.moveTo(0, by); ctx.lineTo(width, by); ctx.stroke()
                ctx.setLineDash([])
            }
            drawSeries(ctx, chart.secondary, chart.secondaryColor, 1.5)
            drawSeries(ctx, chart.series, chart.color, 2)
        }
    }
}
