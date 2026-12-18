import QtQuick
import ovras.advsettings

// Frame time history: one or two series against the frame budget line.
// Only repaints when its data changes, never on a timer.
Canvas {
    id: chart
    property var series: []        // primary values (ms)
    property var secondary: []     // optional second series (ms)
    property real budget: 0        // ms, dashed reference line
    property color color: Theme.accent
    property color secondaryColor: Theme.textMuted
    property int capacity: 90

    implicitHeight: 120
    renderStrategy: Canvas.Cooperative

    onSeriesChanged: requestPaint()
    onSecondaryChanged: requestPaint()
    onBudgetChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onColorChanged: requestPaint()
    Connections {
        target: Theme
        function onPaletteChanged() { chart.requestPaint() }
    }

    function maxValue() {
        var m = budget > 0 ? budget * 1.25 : 1
        for (var i = 0; i < series.length; ++i) m = Math.max(m, series[i])
        for (var j = 0; j < secondary.length; ++j) m = Math.max(m, secondary[j])
        return m * 1.05
    }

    function drawSeries(ctx, data, stroke, fill) {
        if (data.length < 2) return
        var top = maxValue()
        var step = width / (capacity - 1)
        var offset = (capacity - data.length) * step
        ctx.beginPath()
        for (var i = 0; i < data.length; ++i) {
            var x = offset + i * step
            var y = height - (data[i] / top) * (height - 4) - 2
            if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y)
        }
        ctx.lineWidth = 2
        ctx.strokeStyle = stroke
        ctx.lineJoin = "round"
        ctx.stroke()
        if (fill) {
            ctx.lineTo(offset + (data.length - 1) * step, height)
            ctx.lineTo(offset, height)
            ctx.closePath()
            ctx.fillStyle = fill
            ctx.fill()
        }
    }

    onPaint: {
        var ctx = getContext("2d")
        ctx.reset()
        var top = maxValue()
        // Grid
        ctx.strokeStyle = Theme.divider
        ctx.lineWidth = 1
        for (var g = 1; g < 4; ++g) {
            var gy = Math.round(height * g / 4) + 0.5
            ctx.beginPath(); ctx.moveTo(0, gy); ctx.lineTo(width, gy); ctx.stroke()
        }
        drawSeries(ctx, secondary, secondaryColor, null)
        drawSeries(ctx, series, color, Qt.rgba(color.r, color.g, color.b, 0.12))
        if (budget > 0) {
            var by = Math.round(height - (budget / top) * (height - 4) - 2) + 0.5
            ctx.strokeStyle = Theme.warning
            ctx.lineWidth = 1.5
            ctx.setLineDash([6, 5])
            ctx.beginPath(); ctx.moveTo(0, by); ctx.lineTo(width, by); ctx.stroke()
            ctx.setLineDash([])
        }
    }
}
