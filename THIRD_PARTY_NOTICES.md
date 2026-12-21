# Third-party notices

OpenVR Advanced Settings is licensed under the GNU General Public License v3.0
(see `LICENSE`). It ships the third-party resources listed below, each under its
own license. Every resource is bundled with the application; nothing is loaded
from a CDN or a remote server at runtime.

The machine-readable record of every icon (key, original name, source, URL,
author, license and attribution) is in
`src/res/third_party/icons/manifest.json`. The icons are regenerated with
`tools/icons/build_icons.py`.

## Interface icons: Flaticon UIcons

- Files: `src/res/third_party/icons/flaticon-uicons/*.svg`, embedded as paths in
  `src/res/qml/v2/icons.js`
- Source: UIcons, "Regular Rounded" family, version 3.3.1
  (npm package `@flaticon/flaticon-uicons`), https://www.flaticon.com/uicons
- Author: Flaticon (Freepik Company S.L.)
- License: Flaticon License, free use with attribution,
  https://www.flaticon.com/legal
- Attribution: **Uicons by [Flaticon](https://www.flaticon.com/uicons)**. The
  attribution is also shown in the application under Settings > About.
- Modifications: glyphs converted from the icon font to SVG paths (vertical flip
  and scaling to a 24-unit view box). Shapes are unmodified.

Note: the Flaticon License is not a free-software license. The icons may be used
in this application with the attribution above, but they are not covered by the
GPL-3.0 and may not be redistributed separately as an icon set. Projects that
need a GPL-compatible icon set must replace this folder before redistribution.

## Brand logos: Simple Icons

- Files: `src/res/third_party/icons/simple-icons/*.svg` (Steam, HTC Vive, Meta,
  HP, Samsung, NVIDIA, AMD, Intel, GitHub, Discord, YouTube)
- Source: Simple Icons 16.41.0 (npm package `simple-icons`),
  https://simpleicons.org
- License: CC0 1.0 Universal (public domain dedication),
  https://github.com/simple-icons/simple-icons/blob/develop/LICENSE.md
- Trademarks: the logos are trademarks of their respective owners. They are used
  only to identify the corresponding product, hardware or service (for example
  the manufacturer of a connected headset, or a link to the project's Discord),
  never as an action icon, and do not imply endorsement. Each logo's brand
  guidelines URL is recorded in the manifest.

## Interface typeface: Inter

- Files: `third-party/inter/Inter-{Regular,Medium,SemiBold,Bold}.ttf`
- Source: Inter 4.1, https://github.com/rsms/inter, by Rasmus Andersson
- License: SIL Open Font License 1.1, see `third-party/inter/LICENSE-INTER`

## CJK typeface: Noto Sans CJK

- Files: `third-party/noto-sans-cjk/*.otf`
- Source: https://github.com/notofonts/noto-cjk, by Google and Adobe
- License: SIL Open Font License 1.1, see the license file in that folder

## Legacy page icons: Material Symbols

- Files: `src/res/img/**/*.svg` (used by the pages inherited from version 6)
- Source: Material Symbols by Google, https://fonts.google.com/icons
- License: Apache License 2.0, see
  `third-party/material-symbols/LICENSE-MATERIAL-SYMBOLS` and
  `third-party/material-symbols/README.md`

## OpenVR SDK

- Files: `third-party/openvr`
- Source: https://github.com/ValveSoftware/openvr, by Valve Corporation
- License: BSD 3-Clause, see `third-party/openvr/LICENSE`

## NVIDIA NVAPI declarations

- Files: `src/vrchat_performance/nvidia_profile_win.cpp` declares the few
  NVAPI structures, function IDs and status codes it uses, and
  `src/vrchat_performance/perf_constants.h` the driver setting IDs and values
- Source: NVAPI SDK, `nvapi.h`, `nvapi_interface.h` and
  `NvApiDriverSettings.h`, https://github.com/NVIDIA/nvapi
- License: MIT License (SPDX-License-Identifier: MIT), Copyright (c) 2019-2026 NVIDIA
  Corporation & Affiliates
- The NVAPI library itself (`nvapi64.dll`) is part of the NVIDIA driver and is
  not shipped with this application. License text:
  `third-party/nvapi/LICENSE.txt`.
