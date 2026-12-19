# Third-party notices

The source code of this project is MIT-licensed (see `LICENSE`). It uses the components below.

## Licence of the release binaries

The `.deb` and `.tar.gz` packages contain code from CGAL's 2D Triangulation package, which is
licensed under **GPL-3.0-or-later** (or a commercial licence from GeometryFactory). The program
binaries are therefore distributed under the terms of the GNU General Public License,
version 3 or later: <https://www.gnu.org/licenses/gpl-3.0.html>. The complete corresponding
source code is this repository at the tag of the release.

## Components

| Component | Version | Licence | Use |
|---|---|---|---|
| [CGAL](https://www.cgal.org) | system package `libcgal-dev` | Triangulation_2: GPL-3.0-or-later; Kernel: LGPL-3.0-or-later | Delaunay triangulation, exact predicates (header-only, compiled in) |
| [GMP](https://gmplib.org) | system package `libgmp10` | LGPL-3.0-or-later or GPL-2.0-or-later | number types used by CGAL (linked dynamically) |
| [Dear ImGui](https://github.com/ocornut/imgui) | 1.91.9 | MIT, Copyright (c) 2014-2025 Omar Cornut | user interface (vendored in `include/third_parties/imgui`) |
| [ImPlot](https://github.com/epezent/implot) | 0.17 | MIT, Copyright (c) 2023 Evan Pezent | plot area (vendored in `include/third_parties/implot`) |
| [stb](https://github.com/nothings/stb) | — | MIT or public domain, Copyright (c) 2017 Sean Barrett | image loading (vendored in `include/third_parties/stb`) |
| [GLFW](https://www.glfw.org) | system package `libglfw3` | Zlib | window and input (linked dynamically) |
| [Dripicons V2](https://github.com/amitjakhu/dripicons) by Amit Jakhu | 2.0 | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) | button icons, embedded unchanged in `include/assets/icons/dripicon_v2.h` |
| [DejaVu Sans](https://dejavu-fonts.github.io) | system package `fonts-dejavu-core` | Bitstream Vera / DejaVu licence | UI font of the packaged builds (not bundled) |
| Nasalization by Typodermic Fonts | — | Typodermic freeware EULA (no redistribution) | UI font when running from a source checkout only; **not** included in the packages |

The MIT licence text that applies to Dear ImGui, ImPlot and stb is the same as in `LICENSE`, with
the copyright lines shown above.
