#!/usr/bin/env python3
"""Builds the V2 icon set from the two external sources.

Usage: build_icons.py <flaticon-uicons package dir> <simple-icons package dir>

* Interface icons: Flaticon UIcons, "Regular Rounded" family
  (npm @flaticon/flaticon-uicons). Each glyph is converted from the
  webfont into a standalone 24x24 SVG path.
* Brand logos: Simple Icons (npm simple-icons, CC0-1.0), copied unchanged.

Outputs, relative to the repository root:
  src/res/third_party/icons/flaticon-uicons/<name>.svg
  src/res/third_party/icons/simple-icons/<name>.svg
  src/res/third_party/icons/manifest.json   (source, URL, licence per icon)
  src/res/qml/v2/icons.js                    (path data used by Icon.qml)

Requires fontTools. Nothing is downloaded at run time by the application.
"""
import json
import os
import re
import sys

from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

# Application icon name -> Flaticon UIcons Regular Rounded name.
UI_ICONS = {
    # navigation
    "dashboard": "apps",
    "performance": "tachometer-fast",
    "visuals": "palette",
    "diagnostics": "pulse",
    "playspace": "arrows",
    "audio": "volume",
    "controllers": "gamepad",
    "profiles": "layers",
    "settings": "settings",
    # actions
    "check": "check",
    "close": "cross-small",
    "plus": "plus-small",
    "minus": "minus-small",
    "refresh": "refresh",
    "export": "file-export",
    "import": "file-import",
    "copy": "duplicate",
    "trash": "trash",
    "edit": "pencil",
    "play": "play",
    "chevronRight": "angle-small-right",
    "chevronDown": "angle-small-down",
    "chevronLeft": "angle-small-left",
    "power": "power",
    "folder": "folder",
    "archive": "archive",
    "restore": "undo",
    "external": "arrow-up-right-from-square",
    # status
    "alert": "triangle-warning",
    "info": "info",
    "error": "cross-circle",
    "success": "check-circle",
    "shield": "shield-check",
    "help": "interrogation",
    # hardware and data
    "headset": "vr-cardboard",
    "controller": "gamepad",
    "tracker": "location-crosshairs",
    "basestation": "broadcast-tower",
    "battery": "battery-half",
    "cpu": "microchip",
    "monitor": "screen",
    "resolution": "expand",
    "clock": "clock",
    "chart": "chart-histogram",
    "mic": "microphone",
    "keyboard": "keyboard",
    "haptics": "waveform-path",
    "link": "link",
    "globe": "globe",
    "bell": "bell",
    "eye": "eye",
    "rotate": "rotate-right",
    "drag": "hand",
    "floor": "floor-layer",
    "target": "target",
    "palette": "palette",
    "sun": "sun",
    "moon": "moon",
    "contrast": "circle-half-stroke",
    "textSize": "text-size",
}

# Application icon name -> Simple Icons slug.
BRAND_ICONS = {
    "brandSteam": "steam",
    "brandHtcVive": "htcvive",
    "brandMeta": "meta",
    "brandHp": "hp",
    "brandSamsung": "samsung",
    "brandNvidia": "nvidia",
    "brandAmd": "amd",
    "brandIntel": "intel",
    "brandGithub": "github",
    "brandDiscord": "discord",
    "brandYoutube": "youtube",
}

UICONS_URL = "https://www.flaticon.com/uicons/interface-icons"
UICONS_LICENSE = "Flaticon License (free with attribution)"
UICONS_ATTRIBUTION = "Uicons by Flaticon (https://www.flaticon.com/uicons)"
SI_URL = "https://simpleicons.org/?q={slug}"
SI_LICENSE = "CC0-1.0"


def fmt(v):
    s = f"{v:.3f}".rstrip("0").rstrip(".")
    return "0" if s == "-0" else s


def glyph_path(font, codepoint):
    glyph_set = font.getGlyphSet()
    name = font.getBestCmap()[codepoint]
    em = font["head"].unitsPerEm
    scale = 24.0 / em
    pen = SVGPathPen(glyph_set, ntos=fmt)
    # Font units are y-up with the glyph in [0, em]; SVG is y-down.
    glyph_set[name].draw(TransformPen(pen, (scale, 0, 0, -scale, 0, 24.0)))
    return pen.getCommands()


def main():
    uicons_dir, si_dir = sys.argv[1], sys.argv[2]
    root = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
    out_ui = os.path.join(root, "src/res/third_party/icons/flaticon-uicons")
    out_si = os.path.join(root, "src/res/third_party/icons/simple-icons")
    os.makedirs(out_ui, exist_ok=True)
    os.makedirs(out_si, exist_ok=True)

    css = open(os.path.join(uicons_dir, "css/regular/rounded.css")).read()
    codepoints = dict(re.findall(
        r'\.fi-rr-([a-z0-9-]+):before\{content:"\\([0-9a-f]+)"\}', css))
    woff = [f for f in os.listdir(os.path.join(uicons_dir, "css"))
            if f.startswith("uicons-regular-rounded") and f.endswith(".woff")][0]
    font = TTFont(os.path.join(uicons_dir, "css", woff))
    version = json.load(open(os.path.join(uicons_dir, "package.json")))["version"]
    si_version = json.load(open(os.path.join(si_dir, "package.json")))["version"]

    paths = {}
    manifest = []
    for key, name in UI_ICONS.items():
        d = glyph_path(font, int(codepoints[name], 16))
        paths[key] = {"d": d, "brand": False}
        with open(os.path.join(out_ui, name + ".svg"), "w") as f:
            f.write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24">'
                    f'<path d="{d}"/></svg>\n')
        manifest.append({"key": key, "name": name, "file": f"flaticon-uicons/{name}.svg",
                         "source": "Flaticon UIcons Regular Rounded " + version,
                         "url": UICONS_URL, "author": "Flaticon (Freepik Company)",
                         "license": UICONS_LICENSE, "attribution": UICONS_ATTRIBUTION})

    for key, slug in BRAND_ICONS.items():
        svg = open(os.path.join(si_dir, "icons", slug + ".svg")).read()
        d = re.search(r'<path d="([^"]+)"', svg).group(1)
        meta = next(i for i in json.load(open(os.path.join(si_dir, "data/simple-icons.json")))
                    if i.get("slug", "") == slug
                    or re.sub(r"[^a-z0-9]", "", i["title"].lower()) == slug)
        paths[key] = {"d": d, "brand": True, "color": "#" + meta["hex"]}
        with open(os.path.join(out_si, slug + ".svg"), "w") as f:
            f.write(svg if svg.endswith("\n") else svg + "\n")
        manifest.append({"key": key, "name": meta["title"], "file": f"simple-icons/{slug}.svg",
                         "source": "Simple Icons " + si_version, "url": SI_URL.format(slug=slug),
                         "brandSource": meta.get("source", ""), "license": SI_LICENSE,
                         "note": "Trademark of its owner, used to identify the product only."})

    with open(os.path.join(root, "src/res/third_party/icons/manifest.json"), "w") as f:
        json.dump(manifest, f, indent=2)
        f.write("\n")

    with open(os.path.join(root, "src/res/qml/v2/icons.js"), "w") as f:
        f.write(".pragma library\n")
        f.write("// Generated by tools/icons/build_icons.py, do not edit by hand.\n")
        f.write("// Interface icons: Flaticon UIcons Regular Rounded (Flaticon License,\n")
        f.write("// attribution in THIRD_PARTY_NOTICES.md and Settings > About).\n")
        f.write("// Brand logos: Simple Icons (CC0-1.0).\n\n")
        f.write("var icons = {\n")
        for key, v in paths.items():
            extra = f', color: "{v["color"]}"' if v["brand"] else ""
            f.write(f'    "{key}": {{ brand: {str(v["brand"]).lower()}{extra},\n        d: "{v["d"]}" }},\n')
        f.write("};\n\n")
        f.write("function path(name) {\n    var i = icons[name];\n    return i ? i.d : \"\";\n}\n\n")
        f.write("function isBrand(name) {\n    var i = icons[name];\n    return i ? i.brand : false;\n}\n\n")
        f.write("function brandColor(name) {\n    var i = icons[name];\n    return i && i.color ? i.color : \"\";\n}\n")
    print(f"{len(UI_ICONS)} interface icons, {len(BRAND_ICONS)} brand logos")


if __name__ == "__main__":
    main()
