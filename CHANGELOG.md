# Changelog

## v1.0.0 - 2026-12-19

First release.

### Added
- Clipped Voronoi cells (CGAL Delaunay triangulation) that update live while you add, remove, pan and zoom.
- Neighbouring cells always get different colours, and a cell keeps its colour while the view moves.
- Zoom limited to 10x in and 10x out of the fitted view; equal scale on both axes.
- Save and load point files (`x y` per line, up to 1000 points, |x|, |y| <= 1e15).
- Example point sets in `examples/`.
- Geometry, colouring and UI tests (CTest), GitHub Actions CI and release packages (`.deb`, `.tar.gz`).

### Fixed
- Unequal axis scales made cell borders look wrong.
- Very large coordinates (e.g. 1e308) caused undefined behaviour in the plot.
