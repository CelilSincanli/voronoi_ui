#include "voronoi.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <utility>
#include <vector>

namespace {

// Clips a counter-clockwise polygon to the points at least as close to `site` as to `neighbour`.
std::vector<Point_2> ClipByBisector(const std::vector<Point_2>& poly,
                                    const Point_2& site,
                                    const Point_2& neighbour) {
    const double nx = neighbour.x() - site.x();
    const double ny = neighbour.y() - site.y();

    // Signed distance (scaled) from the bisector, negative on the side of `site`.
    // Measured from the site so that it stays accurate far from the origin.
    const double half = 0.5 * (nx * nx + ny * ny);
    auto side = [&](const Point_2& p) {
        return (p.x() - site.x()) * nx + (p.y() - site.y()) * ny - half;
    };
    auto inside = [&](const Point_2& p) { return side(p) <= 0.0; };
    auto intersect = [&](const Point_2& p1, const Point_2& p2) {
        const double d1 = side(p1);
        const double t = d1 / (d1 - side(p2));
        return Point_2(p1.x() + t * (p2.x() - p1.x()), p1.y() + t * (p2.y() - p1.y()));
    };

    std::vector<Point_2> result;
    if (poly.empty()) return result;

    size_t n = poly.size();
    for (size_t i = 0; i < n; ++i) {
        const Point_2& cur = poly[i];
        const Point_2& prev = poly[(i + n - 1) % n];
        bool cur_in = inside(cur);
        bool prev_in = inside(prev);

        if (cur_in) {
            if (!prev_in) {
                result.push_back(intersect(prev, cur));
            }
            result.push_back(cur);
        } else if (prev_in) {
            result.push_back(intersect(prev, cur));
        }
    }
    return result;
}

// Area of a counter-clockwise polygon, as a fan of triangles around its first vertex.
double PolygonArea(const std::vector<Point_2>& poly) {
    double twice_area = 0.0;
    for (size_t i = 2; i < poly.size(); ++i) {
        const double ax = poly[i - 1].x() - poly[0].x();
        const double ay = poly[i - 1].y() - poly[0].y();
        const double bx = poly[i].x() - poly[0].x();
        const double by = poly[i].y() - poly[0].y();
        twice_area += ax * by - bx * ay;
    }
    return 0.5 * twice_area;
}

}  // anonymous namespace

std::vector<VoronoiCell> ComputeClippedCells(const std::vector<Point_2>& sites, const Box& box) {
    std::vector<VoronoiCell> cells;
    if (sites.empty()) return cells;

    // Build Delaunay triangulation.
    DT dt;
    dt.insert(sites.begin(), sites.end());

    // Every edge joins two sites whose cells may touch.
    std::map<DT::Vertex_handle, std::vector<Point_2>> neighbours;
    for (auto e = dt.finite_edges_begin(); e != dt.finite_edges_end(); ++e) {
        DT::Vertex_handle v1 = e->first->vertex(dt.cw(e->second));
        DT::Vertex_handle v2 = e->first->vertex(dt.ccw(e->second));
        neighbours[v1].push_back(v2->point());
        neighbours[v2].push_back(v1->point());
    }

    // For each vertex, clip the box by all bisectors with its neighbours.
    for (auto v = dt.finite_vertices_begin(); v != dt.finite_vertices_end(); ++v) {
        DT::Vertex_handle vh = v;
        Point_2 site = vh->point();

        // Start with the box as a CCW polygon.
        std::vector<Point_2> poly = {
            Point_2(box.min_x, box.min_y),
            Point_2(box.max_x, box.min_y),
            Point_2(box.max_x, box.max_y),
            Point_2(box.min_x, box.max_y)
        };

        // Clip by each neighbour's bisector.
        auto it = neighbours.find(vh);
        if (it != neighbours.end()) {
            for (const auto& nb : it->second) {
                poly = ClipByBisector(poly, site, nb);
                if (poly.size() < 3) break;
            }
        }

        // Leave out cells that miss the box. The limit is relative, so zooming in is safe.
        const double box_area = (box.max_x - box.min_x) * (box.max_y - box.min_y);
        if (PolygonArea(poly) <= 1e-14 * box_area) continue;

        VoronoiCell cell;
        cell.site = site;
        cell.polygon = poly;
        cells.push_back(cell);
    }

    // Fill symmetric neighbour lists using the Delaunay pairs, keeping only cells that
    // survived the clip (i.e. are present in the returned vector).
    const std::size_t n = cells.size();
    std::map<std::pair<double, double>, std::size_t> site_to_index;
    for (std::size_t i = 0; i < n; ++i) {
        site_to_index.emplace(std::make_pair(cells[i].site.x(), cells[i].site.y()), i);
    }
    // Rebuild neighbour lists from the Delaunay edges directly (deduplicated, symmetric).
    for (std::size_t i = 0; i < n; ++i) cells[i].neighbours.clear();
    for (auto e = dt.finite_edges_begin(); e != dt.finite_edges_end(); ++e) {
        DT::Vertex_handle v1 = e->first->vertex(dt.cw(e->second));
        DT::Vertex_handle v2 = e->first->vertex(dt.ccw(e->second));
        auto it1 = site_to_index.find(std::make_pair(v1->point().x(), v1->point().y()));
        auto it2 = site_to_index.find(std::make_pair(v2->point().x(), v2->point().y()));
        if (it1 == site_to_index.end() || it2 == site_to_index.end()) continue;
        const std::size_t a = it1->second;
        const std::size_t b = it2->second;
        if (a == b) continue;
        if (std::find(cells[a].neighbours.begin(), cells[a].neighbours.end(), b) == cells[a].neighbours.end())
            cells[a].neighbours.push_back(b);
        if (std::find(cells[b].neighbours.begin(), cells[b].neighbours.end(), a) == cells[b].neighbours.end())
            cells[b].neighbours.push_back(a);
    }

    return cells;
}

std::vector<int> ColourCells(const std::vector<VoronoiCell>& cells, int palette_size, const std::vector<int>& preferred) {
    const std::size_t n = cells.size();
    std::vector<int> colour(n, -1);
    if (n == 0) return colour;
    if (palette_size < 1) palette_size = 1;

    // Smallest-last order: repeatedly remove a cell with the fewest remaining neighbours.
    std::vector<std::size_t> order;
    order.reserve(n);
    std::vector<bool> removed(n, false);
    for (std::size_t step = 0; step < n; ++step) {
        std::size_t best = 0;
        std::size_t best_deg = n;
        for (std::size_t i = 0; i < n; ++i) {
            if (removed[i]) continue;
            std::size_t deg = 0;
            for (std::size_t nb : cells[i].neighbours) {
                if (!removed[nb]) ++deg;
            }
            if (deg < best_deg) {
                best_deg = deg;
                best = i;
                if (deg == 0) break;
            }
        }
        removed[best] = true;
        order.push_back(best);
    }

    // Colour in REVERSE removal order: each cell has at most 5 already-coloured neighbours.
    // A `preferred` vector is only honoured when it is exactly the right size; otherwise
    // it is treated as "none" (see the header contract).
    const bool use_preferred = (preferred.size() == n);
    for (std::size_t k = n; k-- > 0;) {
        const std::size_t i = order[k];
        std::vector<bool> used(palette_size, false);
        for (std::size_t nb : cells[i].neighbours) {
            if (colour[nb] >= 0 && colour[nb] < palette_size) used[colour[nb]] = true;
        }
        int choice = -1;
        if (use_preferred && preferred[i] >= 0 &&
            preferred[i] < palette_size && !used[preferred[i]]) {
            choice = preferred[i];
        } else {
            for (int c = 0; c < palette_size; ++c) {
                if (!used[c]) { choice = c; break; }
            }
        }
        colour[i] = choice;
    }
    return colour;
}

bool SavePoints(const std::string& path, const std::vector<Point_2>& points) {
    std::ofstream ofs(path);
    if (!ofs.is_open()) return false;

    ofs << std::setprecision(17);  // enough digits to restore every double exactly
    for (const auto& p : points) {
        ofs << p.x() << ' ' << p.y() << '\n';
    }

    ofs.flush();
    if (ofs.bad()) return false;
    return true;
}

bool LoadPoints(const std::string& path, std::vector<Point_2>& points) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) return false;

    std::vector<Point_2> result;
    std::string line;

    while (std::getline(ifs, line)) {
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;  // blank line

        std::istringstream fields(line);
        double x = 0.0;
        double y = 0.0;
        if (!(fields >> x >> y) || !std::isfinite(x) || !std::isfinite(y)) return false;
        if (std::fabs(x) > kMaxCoordinate || std::fabs(y) > kMaxCoordinate) return false;
        fields >> std::ws;
        if (!fields.eof()) return false;  // extra text after the two numbers

        result.emplace_back(x, y);
    }

    if (ifs.bad()) return false;

    points = std::move(result);
    return true;
}
