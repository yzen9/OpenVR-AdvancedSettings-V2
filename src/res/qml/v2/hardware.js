.pragma library
// Display helpers for hardware data reported by OpenVR.

// Simple Icons logo for a manufacturer name reported by the runtime, or ""
// when there is no matching logo (the name is then shown as text only).
function brandIcon(manufacturer) {
    var m = (manufacturer || "").toLowerCase();
    // Valve only has a wordmark, unreadable at icon size: name shown as text.
    if (m.indexOf("htc") >= 0) return "brandHtcVive";
    if (m.indexOf("oculus") >= 0 || m.indexOf("meta") >= 0) return "brandMeta";
    if (m.indexOf("samsung") >= 0) return "brandSamsung";
    if (m === "hp" || m.indexOf("hewlett") >= 0) return "brandHp";
    return "";
}

// Wording for the tracking result names DiagnosticsTabController reports.
function trackingText(dev, qsTr) {
    if (!dev.connected) return qsTr("Disconnected");
    if (dev.type === "basestation") return qsTr("Connected");
    switch (dev.tracking) {
    case "ok": return qsTr("Tracking");
    case "outOfRange": return qsTr("Out of range");
    case "calibrating": return qsTr("Calibrating");
    case "rotationOnly": return qsTr("Rotation only");
    default: return qsTr("Not tracking");
    }
}

function needsAttention(dev) {
    return !dev.connected || (dev.type !== "basestation" && dev.tracking !== "ok");
}
