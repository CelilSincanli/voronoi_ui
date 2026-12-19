# Voronoi Diagram Playground

An interactive Voronoi diagram editor built with Dear ImGui, ImPlot and CGAL. Place points with the mouse,
draw their Voronoi cells, and save or load point sets.

## Features

- **Edit points:** left-click adds a point, right-click removes the last one (up to 1000 points).
- **Draw:** shows the Voronoi cell of every point. The cells always fill the visible area, also for one
  point, two points or points on one line, and they follow the view while you pan and zoom.
- **Colours:** neighbouring cells never share a colour, and a cell keeps its colour while you pan, zoom
  or add points elsewhere.
- **True geometry:** both axes always use the same scale, so cell borders are perpendicular to the line
  between two points.
- **Navigate:** middle-drag pans, the mouse wheel zooms. Zoom is limited to 10x in and 10x out,
  measured from the view that fits all points.
- **Align Center:** fits the view to all points with a 10% margin.
- **Save / Load:** reads and writes the file named in the *File* field (default `voronoi_points.txt`).
  Load is also on the start screen.

## File format

One point per line, `x y`, separated by spaces or tabs. Empty lines are ignored. Files are written with
17 significant digits, so a saved diagram loads back exactly. A file is refused (and the current points
are kept) if a line is malformed, a value is not finite, |x| or |y| is above 1e15, or it holds more than
1000 points.

```
1.5 4.0
3.9150943396226419 1.7463235294117647
```

## Project structure

```
voronoi_ui
├── CMakeLists.txt
├── dependencies.txt           apt packages for Ubuntu
├── include
│   ├── voronoi.hpp            geometry: clipped cells, neighbour colouring, save/load
│   ├── voronoi_ui.hpp         the application class
│   ├── assets                 fonts, icons, images
│   └── third_parties          imgui, implot, stb
└── src
    ├── main.cpp
    ├── voronoi.cpp            cells = view box clipped by the bisectors to each Delaunay neighbour
    ├── voronoi_ui.cpp         window, start screen, notifications
    └── diagram_screen.cpp     plot, mouse input, colours, buttons, save/load
```

## Prerequisites

Ubuntu with a C++17 compiler (tested with g++ 9.4), CMake 3.10+, OpenGL, GLFW 3 and CGAL 5.
Dear ImGui, ImPlot and stb are included in `include/third_parties`.

```sh
sudo apt update
sudo xargs -a dependencies.txt apt install -y
```

## Building

```sh
cmake -S . -B build
cmake --build build -j
```

The build type defaults to `Release`. That matters: the cells are recomputed on every frame while you
pan or zoom, and with 1000 points an unoptimised build is more than 10 times slower.
For a debug build, add `-DCMAKE_BUILD_TYPE=Debug` to the first command.

## Running

```sh
./build/voronoi_ui
```

## License

This project is licensed under the MIT License. See the LICENSE file for details.
