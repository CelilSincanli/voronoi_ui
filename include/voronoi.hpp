#ifndef VORONOI_HPP
#define VORONOI_HPP

#include <string>
#include <vector>

#include <CGAL/Delaunay_triangulation_2.h>
#include <CGAL/Exact_predicates_inexact_constructions_kernel.h>

typedef CGAL::Exact_predicates_inexact_constructions_kernel K;
typedef CGAL::Delaunay_triangulation_2<K> DT;
typedef K::Point_2 Point_2;

/// Axis-aligned rectangle with min_x < max_x and min_y < max_y.
struct Box {
    double min_x;
    double min_y;
    double max_x;
    double max_y;
};

/// One Voronoi cell, clipped to a box.
struct VoronoiCell {
    Point_2 site;
    std::vector<Point_2> polygon;  ///< Convex, counter-clockwise, first vertex not repeated.
};

/// Computes the Voronoi cell of every distinct site, clipped to `box`.
/// The cells cover the box exactly, without gaps or overlaps. Duplicate sites give one cell.
/// Sites may lie outside the box; cells that do not intersect the box are left out.
/// Works for any number of sites, including 0, 1, 2 and all sites on one line.
std::vector<VoronoiCell> ComputeClippedCells(const std::vector<Point_2>& sites, const Box& box);

/// Writes one "x y" line per point, with enough digits to read back the same doubles.
/// Returns false if the file cannot be written completely.
bool SavePoints(const std::string& path, const std::vector<Point_2>& points);

/// Maximum allowed absolute value of a coordinate loaded from a file.
///
/// Chosen so that the span between any two loaded coordinates (max - min) stays far below
/// DBL_MAX and never overflows to infinity, keeping the plot's axis range finite and within
/// a range ImPlot can handle. LoadPoints rejects any coordinate whose absolute value exceeds
/// this limit.
constexpr double kMaxCoordinate = 1.0e15;

/// Reads a file written by SavePoints. Empty lines are allowed.
/// On any error (missing file, malformed line, extra text, non-finite number, or a coordinate
/// whose absolute value exceeds kMaxCoordinate) returns false and leaves `points` unchanged.
bool LoadPoints(const std::string& path, std::vector<Point_2>& points);

#endif  // VORONOI_HPP
