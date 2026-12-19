// Independent checks for VoronoiCell::neighbours and ColourCells (feature of 2026-12-19).
// "Neighbours" are checked against geometry: two cells whose polygons share a border segment of
// positive length must list each other, so that "neighbours get different colours" means what a user sees.
#include "voronoi.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { ++checks; if (!(c)) { ++fails; if (fails <= 15) { printf("FAIL %s: ", name); printf(__VA_ARGS__); puts(""); } } } while (0)

// True if an edge of a and an edge of b lie on one line and overlap by more than eps.
static bool ShareBorder(const VoronoiCell& a, const VoronoiCell& b, double eps) {
    const auto& P = a.polygon; const auto& Q = b.polygon;
    for (size_t i = 0; i < P.size(); ++i) {
        const Point_2 &p1 = P[i], &p2 = P[(i + 1) % P.size()];
        double dx = p2.x() - p1.x(), dy = p2.y() - p1.y(), len = std::hypot(dx, dy);
        if (len <= eps) continue;
        for (size_t j = 0; j < Q.size(); ++j) {
            const Point_2 &q1 = Q[j], &q2 = Q[(j + 1) % Q.size()];
            double d1 = std::fabs((q1.x() - p1.x()) * dy - (q1.y() - p1.y()) * dx) / len;
            double d2 = std::fabs((q2.x() - p1.x()) * dy - (q2.y() - p1.y()) * dx) / len;
            if (d1 > eps || d2 > eps) continue;
            double t1 = ((q1.x() - p1.x()) * dx + (q1.y() - p1.y()) * dy) / len;
            double t2 = ((q2.x() - p1.x()) * dx + (q2.y() - p1.y()) * dy) / len;
            double overlap = std::min(len, std::max(t1, t2)) - std::max(0.0, std::min(t1, t2));
            if (overlap > eps) return true;
        }
    }
    return false;
}

static void Verify(const char* name, const std::vector<Point_2>& sites, const Box& box) {
    auto cells = ComputeClippedCells(sites, box);
    const size_t n = cells.size();
    const double eps = 1e-9 * std::max(box.max_x - box.min_x, box.max_y - box.min_y);
    for (size_t i = 0; i < n; ++i) {
        auto nb = cells[i].neighbours;
        std::sort(nb.begin(), nb.end());
        CHECK(std::adjacent_find(nb.begin(), nb.end()) == nb.end(), "cell %zu lists a neighbour twice", i);
        for (size_t j : nb) {
            CHECK(j < n, "cell %zu: neighbour index %zu out of range (%zu cells)", i, j, n);
            if (j >= n) continue;
            CHECK(j != i, "cell %zu lists itself", i);
            const auto& back = cells[j].neighbours;
            CHECK(std::find(back.begin(), back.end(), i) != back.end(), "cells %zu and %zu: list not symmetric", i, j);
        }
        for (size_t j = i + 1; j < n; ++j)
            if (ShareBorder(cells[i], cells[j], eps))
                CHECK(std::find(nb.begin(), nb.end(), j) != nb.end(), "cells %zu and %zu share a border but are not neighbours", i, j);
    }
    for (int palette : {6, 8}) {
        auto col = ColourCells(cells, palette, {});
        CHECK(col.size() == n, "palette %d: %zu colours for %zu cells", palette, col.size(), n);
        if (col.size() != n) continue;
        for (size_t i = 0; i < n; ++i) {
            CHECK(col[i] >= 0 && col[i] < palette, "palette %d: colour %d out of range", palette, col[i]);
            for (size_t j : cells[i].neighbours)
                if (j < n) CHECK(col[i] != col[j], "palette %d: neighbours %zu and %zu both have colour %d", palette, i, j, col[i]);
        }
        auto again = ColourCells(cells, palette, col);
        CHECK(again == col, "palette %d: a valid preferred colouring was not kept", palette);
        auto wrong = ColourCells(cells, palette, std::vector<int>(n + 3, 0));
        bool ok = wrong.size() == n;
        for (size_t i = 0; ok && i < n; ++i)
            for (size_t j : cells[i].neighbours) ok &= j >= n || wrong[i] != wrong[j];
        CHECK(ok, "palette %d: wrong-sized preferred gives an invalid colouring", palette);
    }
    // One preferred colour that clashes with a neighbour must be changed; the others are kept.
    if (n >= 2) {
        auto col = ColourCells(cells, 8, {});
        size_t i = 0; while (i < n && cells[i].neighbours.empty()) ++i;
        if (i < n) {
            auto pref = col; pref[i] = col[cells[i].neighbours[0]];
            auto res = ColourCells(cells, 8, pref);
            bool valid = res.size() == n;
            for (size_t a = 0; valid && a < n; ++a) for (size_t b : cells[a].neighbours) valid &= res[a] != res[b];
            CHECK(valid, "clashing preferred colour gives an invalid colouring");
            size_t kept = 0; for (size_t a = 0; a < n && res.size() == n; ++a) kept += res[a] == pref[a];
            CHECK(kept + 1 >= n || kept * 10 >= n * 9, "only %zu of %zu preferred colours kept after one clash", kept, n);
        }
    }
}

int main() {
    Box b{0, 0, 10, 5};
    std::mt19937 g(5); std::uniform_real_distribution<double> X(0, 10), Y(0, 5);
    Verify("empty", {}, b);
    Verify("one site", {{3, 2}}, b);
    Verify("two sites", {{3, 2}, {6, 4}}, b);
    Verify("collinear", {{1, 2}, {2, 2}, {4, 2}, {7, 2}, {9, 2}}, b);
    Verify("duplicates", {{2, 1}, {2, 1}, {8, 1}, {5, 4}, {5, 4}}, b);
    { std::vector<Point_2> s; for (int i = 0; i < 10; ++i) for (int j = 0; j < 5; ++j) s.push_back({i + .5, j + .5}); Verify("square grid", s, b); }
    { std::vector<Point_2> s; for (int i = 0; i < 12; ++i) s.push_back({5 + 2 * std::cos(i * M_PI / 6), 2.5 + 2 * std::sin(i * M_PI / 6)}); s.push_back({5, 2.5}); Verify("circle with centre", s, b); }
    Verify("sites outside the box", {{-5, 2}, {15, 2}, {5, 20}, {5, 2}}, b);
    for (int r = 0; r < 20; ++r) { std::vector<Point_2> s; for (int i = 0; i < 3 + r * 7; ++i) s.push_back({X(g), Y(g)}); Verify("random", s, b); }
    std::vector<Point_2> s; for (int i = 0; i < 1000; ++i) s.push_back({X(g), Y(g)});
    Verify("random 1000", s, b);
    auto cells = ComputeClippedCells(s, b);
    auto t0 = std::chrono::steady_clock::now(); auto col = ColourCells(cells, 8, {});
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    int used = col.empty() ? 0 : *std::max_element(col.begin(), col.end()) + 1;
    printf("%d colour checks, %d failed; 1000 cells coloured in %.2f ms with %d colours\n", checks, fails, ms, used);
    return fails != 0;
}
