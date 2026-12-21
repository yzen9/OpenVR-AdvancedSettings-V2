#!/usr/bin/env python3
"""Generate QML stand-ins for the C++ singletons so the UI can be rendered
without SteamVR (development tool, never shipped).

Every Q_PROPERTY, signal and invokable of the registered controllers becomes
a property/signal/function of a QML singleton. sample_data.json can give
properties preview values. The real ThemeController is linked into the
preview binary, so it is not stubbed.

Usage: gen_stubs.py <repo root> <output dir> [sample_data.json]
"""
import json
import os
import re
import sys

CONTROLLERS = {
    "OverlayController": "src/overlaycontroller.h",
    "SteamVRTabController": "src/tabcontrollers/SteamVRTabController.h",
    "ChaperoneTabController": "src/tabcontrollers/ChaperoneTabController.h",
    "MoveCenterTabController": "src/tabcontrollers/MoveCenterTabController.h",
    "FixFloorTabController": "src/tabcontrollers/FixFloorTabController.h",
    "AudioTabController": "src/tabcontrollers/AudioTabController.h",
    "StatisticsTabController": "src/tabcontrollers/StatisticsTabController.h",
    "SettingsTabController": "src/tabcontrollers/SettingsTabController.h",
    "UtilitiesTabController": "src/tabcontrollers/UtilitiesTabController.h",
    "VideoTabController": "src/tabcontrollers/VideoTabController.h",
    "RotationTabController": "src/tabcontrollers/RotationTabController.h",
    "PerformanceTabController": "src/tabcontrollers/PerformanceTabController.h",
    "DiagnosticsTabController": "src/tabcontrollers/DiagnosticsTabController.h",
    "ProfilesTabController": "src/tabcontrollers/ProfilesTabController.h",
    "VRChatTabController": "src/tabcontrollers/VRChatTabController.h",
    "VrAlarm": "src/alarm_clock/vr_alarm.h",
}

QML_TYPES = {
    "bool": ("bool", "false"),
    "int": ("int", "0"),
    "unsigned": ("int", "0"),
    "uint": ("int", "0"),
    "float": ("real", "0"),
    "double": ("real", "0"),
    "QString": ("string", '""'),
    "QStringList": ("var", "[]"),
    "QVariantList": ("var", "[]"),
    "QVariantMap": ("var", "({})"),
    "QColor": ("color", '"black"'),
    "QUrl": ("url", '""'),
}


def qml_type(cpp):
    cpp = cpp.replace("const", "").replace("&", "").strip()
    return QML_TYPES.get(cpp, ("var", "undefined"))


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def parse(path):
    text = strip_comments(open(path, encoding="utf-8").read())
    props = []
    for m in re.finditer(r"Q_PROPERTY\s*\((.*?)\)\s*\n", text, flags=re.S):
        parts = m.group(1).split()
        if len(parts) >= 2:
            props.append((parts[0], parts[1]))
    signals, functions = [], []
    section = None
    for line in text.splitlines():
        s = line.strip()
        if re.match(r"^(signals|Q_SIGNALS)\s*:", s):
            section = "signals"
            continue
        if re.match(r"^public\s+slots\s*:", s):
            section = "slots"
            continue
        if re.match(r"^(public|private|protected)(\s+slots)?\s*:", s) or s.startswith("};"):
            section = None
        fm = re.match(r"^(Q_INVOKABLE\s+)?(?:virtual\s+)?([\w:<>]+)\s+(\w+)\s*\((.*)", s)
        if not fm:
            continue
        ret, name, args = fm.group(2), fm.group(3), fm.group(4)
        argc = 0 if args.strip().startswith(")") else args.count(",") + 1
        if section == "signals":
            # full parameter list for typed signals
            params = args.rsplit(")", 1)[0]
            signals.append((name, params))
        elif section == "slots" or fm.group(1):
            functions.append((ret, name, argc))
    return props, signals, functions


def signal_params(params):
    out = []
    for i, p in enumerate(filter(None, [x.strip() for x in params.split(",")])):
        p = p.split("=")[0].strip()
        toks = p.replace("&", " ").replace("*", " ").split()
        if not toks:
            continue
        name = toks[-1] if len(toks) > 1 else "arg%d" % i
        typ = qml_type(" ".join(toks[:-1]) if len(toks) > 1 else toks[0])[0]
        out.append("%s %s" % (typ, name))
    return ", ".join(out)


def main():
    root, outdir = sys.argv[1], sys.argv[2]
    samples = {}
    if len(sys.argv) > 3:
        samples = json.load(open(sys.argv[3], encoding="utf-8"))
    os.makedirs(outdir, exist_ok=True)
    for name, header in CONTROLLERS.items():
        props, signals, functions = parse(os.path.join(root, header))
        sample = samples.get(name, {})
        lines = ["pragma Singleton", "import QtQuick", "", "QtObject {"]
        seen = set()
        for cpp, prop in props:
            if prop in seen:
                continue
            seen.add(prop)
            typ, default = qml_type(cpp)
            if prop in sample:
                default = json.dumps(sample[prop], ensure_ascii=False)
                if typ in ("int", "real", "bool", "string", "color", "url"):
                    pass
                else:
                    default = "(" + default + ")"
            lines.append("    property %s %s: %s" % (typ, prop, default))
        prop_signals = {p + "Changed" for _, p in props}
        for sig, params in signals:
            if sig in prop_signals or sig in seen:
                continue
            seen.add(sig)
            lines.append("    signal %s(%s)" % (sig, signal_params(params)))
        for ret, fn, argc in functions:
            # QML method names must start lower case; such C++ methods are
            # not callable from QML anyway.
            if fn in seen or not fn[0].islower():
                continue
            seen.add(fn)
            args = ", ".join("a%d" % i for i in range(argc))
            ret_default = qml_type(ret)[1] if ret != "void" else ""
            body = ("return %s" % ret_default) if ret_default else ""
            if fn in sample.get("__functions__", {}):
                body = "return " + json.dumps(sample["__functions__"][fn], ensure_ascii=False)
            lines.append("    function %s(%s) { %s }" % (fn, args, body))
        lines.append("}")
        with open(os.path.join(outdir, name + ".qml"), "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
    print("Generated %d stubs in %s" % (len(CONTROLLERS), outdir))


if __name__ == "__main__":
    main()
