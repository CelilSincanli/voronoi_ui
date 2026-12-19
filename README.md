# Voronoi Diagram Playground

[![CI](https://github.com/CelilSincanli/voronoi_ui/actions/workflows/ci.yml/badge.svg)](https://github.com/CelilSincanli/voronoi_ui/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/CelilSincanli/voronoi_ui)](https://github.com/CelilSincanli/voronoi_ui/releases/latest)
[![License: MIT](https://img.shields.io/badge/source-MIT-blue.svg)](LICENSE)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C.svg)
![Platform](https://img.shields.io/badge/platform-Ubuntu%2020.04%20%7C%2022.04%20%7C%2024.04-E95420.svg)

An interactive Voronoi diagram editor built with Dear ImGui, ImPlot and CGAL. Click to place points,
watch their Voronoi cells update live, pan and zoom around, and save or load point sets.

![Adding points, drawing the cells, panning, zooming and loading a file](docs/images/demo.gif)

## Install

Download the latest `.deb` from the [Releases](https://github.com/CelilSincanli/voronoi_ui/releases/latest)
page. It installs on Ubuntu 20.04, 22.04 and 24.04 (x86_64):

```sh
sudo apt install ./voronoi-ui_1.0.0_amd64.deb
voronoi_ui
```

It also adds *Voronoi Diagram Playground* to the application menu. Example point files are installed in
`/usr/share/doc/voronoi_ui/examples/`. Prefer not to install? Unpack the `.tar.gz` and run
`bin/voronoi_ui` (needs `libglfw3`, `libgmp10` and OpenGL 3.3). To build from source, see
[Building](#building).

## Screenshots

| Start screen | Editing |
|---|---|
| ![Start screen with Create and Load buttons](docs/images/start_screen.png) | ![Eight points and their coloured Voronoi cells](docs/images/editing.png) |

The six files in [`examples/`](examples) loaded into the app: golden-angle spiral, Gaussian clusters,
concentric rings, jittered grid, 200 random points and the 1000-point maximum.

![Voronoi diagrams of the six example files](docs/images/examples_gallery.png)

Zoomed in on the 1000-point example:

![Close-up of the 1000-point diagram](docs/images/zoomed_1000.png)

## Features

- **Live cells:** every point gets its Voronoi cell, recomputed while you add, remove, pan and zoom.
  The cells always fill the visible area, including for one point, two points or points on one line.
- **Colours:** neighbouring cells never share a colour, and a cell keeps its colour while you pan, zoom
  or add points elsewhere.
- **True geometry:** both axes always use the same scale, so a border is the perpendicular bisector
  of the two points it separates.
- **Bounded zoom:** 10x in and 10x out, measured from the view that fits all points.
- **Save / Load:** plain-text point files, exact round trip, up to 1000 points.

## Controls

| Action | Input |
|---|---|
| Add a point | left-click in the plot |
| Remove the last point | right-click |
| Pan | middle-drag |
| Zoom | mouse wheel (10x in / 10x out) |
| Show the cells | **Draw** |
| Fit all points with a 10% margin | **Align Center** |
| Save / load the file named in *File* | **Save Diagram** / **Load Diagram** (default `voronoi_points.txt`) |
| Back to the start screen | **<** (top left) |

## How it works

1. The points are inserted into a CGAL Delaunay triangulation (exact predicates, inexact constructions).
2. Each cell starts as the visible box and is clipped (Sutherland-Hodgman) by the perpendicular
   bisector to each of the point's Delaunay neighbours. This gives finite cells even at the hull,
   where true Voronoi cells are unbounded.
3. The cells are coloured from an 8-colour palette by greedy smallest-last colouring of the Delaunay
   graph. A planar graph always has a vertex with at most 5 neighbours, so 6 colours are always enough.
   A cell's previous colour is kept if no neighbour has taken it.

## File format

One point per line, `x y`, separated by spaces or tabs. Empty lines are ignored. Files are written with
17 significant digits, so a saved diagram loads back exactly. A file is refused (and the current points
are kept) if a line is malformed, a value is not finite, |x| or |y| is above 1e15, or it holds more than
1000 points.

```
1.5 4.0
3.9150943396226419 1.7463235294117647
```

## Building

Ubuntu 20.04 or newer with a C++17 compiler, CMake 3.16+, OpenGL 3.3, GLFW 3 and CGAL 5.
Dear ImGui, ImPlot and stb are included in `include/third_parties`.

```sh
sudo apt update
sudo xargs -a dependencies.txt apt install -y
cmake -S . -B build
cmake --build build -j
./build/voronoi_ui
```

The build type defaults to `Release`. That matters: the cells are recomputed on every frame while you
pan or zoom, and with 1000 points an unoptimised build is more than 10 times slower.
For a debug build, add `-DCMAKE_BUILD_TYPE=Debug` to the first command.

Packages are made with CPack: `cd build && cpack -G "DEB;TGZ"`.

**Font:** a source checkout uses the Nasalization font from `include/assets/fonts`. Its licence does not
allow redistribution, so the release packages use DejaVu Sans instead. Set `VORONOI_UI_FONT` to any
`.ttf` file to override both.

## Tests

```sh
cmake -S . -B build -DVORONOI_BUILD_TESTS=ON
cmake --build build -j
cd build && ctest --output-on-failure
```

| Test | What it checks |
|---|---|
| `geometry` | every cell point against a brute-force nearest-site search, cells tile the view, degenerate inputs, save/load round trip and rejected files (~55k checks) |
| `colours` | neighbour lists match shared borders; neighbours never share a colour; colours stay stable (~84k checks) |
| `ui` | drives the real UI in a hidden window: buttons, mouse input, Align Center, 10x zoom stops, colours with 1000 points (38 checks; needs an X display, use `xvfb-run` on a server) |

## CI and releases

[GitHub Actions](.github/workflows/ci.yml) builds and runs all tests on Ubuntu 22.04 and 24.04, and builds
the `.deb` and `.tar.gz` inside an Ubuntu 20.04 container so one package works on all three releases.
Pushing a tag `vX.Y.Z` that matches the version in `CMakeLists.txt` publishes a GitHub release with the
packages, a `SHA256SUMS` file, and the notes from that version's section in [CHANGELOG.md](CHANGELOG.md).

## Project structure

```
voronoi_ui
├── CMakeLists.txt             build, install and CPack rules
├── dependencies.txt           apt packages for Ubuntu
├── include
│   ├── voronoi.hpp            geometry: clipped cells, neighbour colouring, save/load
│   ├── voronoi_ui.hpp         the application class
│   ├── assets                 fonts, icons, images
│   └── third_parties          imgui, implot, stb
├── src
│   ├── main.cpp
│   ├── voronoi.cpp            cells = view box clipped by the bisectors to each Delaunay neighbour
│   ├── voronoi_ui.cpp         window, fonts, start screen, notifications
│   └── diagram_screen.cpp     plot, mouse input, colours, buttons, save/load
├── tests                      geometry, colour and UI tests (CTest)
├── examples                   sample point files
├── packaging                  desktop entry and icon
└── docs/images                screenshots for this README
```

## License

The source code is licensed under the [MIT License](LICENSE). The release binaries include code from
CGAL's 2D Triangulation package, which is GPL-3.0-or-later, so the binaries are distributed under the
GPL. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for all components and their licences.
