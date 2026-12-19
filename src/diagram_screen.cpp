#include "voronoi_ui.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

// 8 fill colours (RGBA, alpha 150) used for the Voronoi cells.
const std::array<ImU32, 8> kPalette = {
    IM_COL32(78, 121, 167, 150),
    IM_COL32(242, 142, 43, 150),
    IM_COL32(225, 87, 89, 150),
    IM_COL32(118, 183, 178, 150),
    IM_COL32(89, 161, 79, 150),
    IM_COL32(237, 201, 72, 150),
    IM_COL32(176, 122, 161, 150),
    IM_COL32(156, 117, 95, 150),
};

} // namespace

void VoronoiUI::RenderNewDiagramScreen() {
    ImVec2 disp = ImGui::GetIO().DisplaySize;
    float w = disp.x;
    float h = disp.y;

    // Top bar with back button
    ImGui::BeginChild("FrameArea", ImVec2(w * 0.99f, h * 0.06f), false, ImGuiWindowFlags_NoScrollbar);
    ImGui::PushFont(iconFont2);
    if (ImGui::Button("U", ImVec2(50, 35))) {
        currentScreen = MAIN_SCREEN;
    }
    ImGui::PopFont();
    ImGui::EndChild();

    // Coordinate frame (plot area)
    ImGui::SetCursorPos(ImVec2(w * 0.0042f, h * 0.06f + 20));
    ImGui::BeginChild("CoordinateFrame", ImVec2(w * 0.72f, h * 0.88f), false, ImGuiWindowFlags_NoScrollbar);
    RenderPlot(ImGui::GetContentRegionAvail());
    ImGui::EndChild();

    // Right controls panel
    ImGui::SetCursorPos(ImVec2(w - w * 0.25f - 10, h * 0.06f + 20));
    ImGui::BeginChild("RightFrame", ImVec2(w * 0.25f, h * 0.88f), false, ImGuiWindowFlags_NoScrollbar);
    RenderControls(w * 0.25f, h * 0.88f);
    ImGui::EndChild();
}

void VoronoiUI::RenderPlot(const ImVec2& size) {
    // Align Center: fit both axes to the plotted sites (with a 10% margin).
    // With ImPlotFlags_Equal, ImPlot uses the larger units/pixel so every site stays visible.
    const bool fit_view_was_set = fit_view && !sites.empty();  // remembered before fit_view is reset below
    if (fit_view && !sites.empty()) {
        ImPlot::SetNextAxesToFit();
        fit_view = false;
    }

    // Apply the fit margin for this frame so SetNextAxesToFit leaves the outermost
    // sites strictly inside the view (read by ImPlot in EndPlot).
    if (fit_view_was_set) {
        ImPlot::PushStyleVar(ImPlotStyleVar_FitPadding, ImVec2(0.1f, 0.1f));
    }

    if (!ImPlot::BeginPlot("Voronoi Space", size,
                           ImPlotFlags_NoLegend | ImPlotFlags_NoFrame | ImPlotFlags_NoMenus |
                           ImPlotFlags_Equal)) {
        if (fit_view_was_set) ImPlot::PopStyleVar();
        return;
    }

    // Keep the visible range finite and within a range ImPlot can handle, even under
    // extreme wheel zoom. Coordinates are bounded by kMaxCoordinate on load.
    ImPlot::SetupAxisLimitsConstraints(ImAxis_X1, -kMaxCoordinate, kMaxCoordinate);
    ImPlot::SetupAxisLimitsConstraints(ImAxis_Y1, -kMaxCoordinate, kMaxCoordinate);

    // Zoom limits: at most 10x in and 10x out, measured from the shape's borders.
    // 1x is the view Align Center gives: upp_fit = max(1.2*bw/px_w, 1.2*bh/px_h).
    // With no sites, or when bw==0 and bh==0, use upp_fit = 10.0/px_w.
    if (plot_px.x >= 1.0f && plot_px.y >= 1.0f) {
        double bw = 0.0, bh = 0.0;
        if (!sites.empty()) {
            double min_x = sites[0].x(), max_x = sites[0].x();
            double min_y = sites[0].y(), max_y = sites[0].y();
            for (const auto& p : sites) {
                if (p.x() < min_x) min_x = p.x();
                if (p.x() > max_x) max_x = p.x();
                if (p.y() < min_y) min_y = p.y();
                if (p.y() > max_y) max_y = p.y();
            }
            bw = max_x - min_x;
            bh = max_y - min_y;
        }
        double upp_fit;
        if (bw == 0.0 && bh == 0.0) {
            upp_fit = 10.0 / static_cast<double>(plot_px.x);
        } else {
            upp_fit = std::max(1.2 * bw / static_cast<double>(plot_px.x),
                               1.2 * bh / static_cast<double>(plot_px.y));
        }
        double x_min = (upp_fit / 10.0) * static_cast<double>(plot_px.x);
        double x_max = (upp_fit * 10.0) * static_cast<double>(plot_px.x);
        double y_min = (upp_fit / 10.0) * static_cast<double>(plot_px.y);
        double y_max = (upp_fit * 10.0) * static_cast<double>(plot_px.y);
        ImPlot::SetupAxisZoomConstraints(ImAxis_X1, x_min, x_max);
        ImPlot::SetupAxisZoomConstraints(ImAxis_Y1, y_min, y_max);
    }

    ImPlot::SetupAxes("X-Axis", "Y-Axis");
    ImPlot::SetupAxisLimits(ImAxis_X1, 0, 10);
    ImPlot::SetupAxisLimits(ImAxis_Y1, 0, 5);

    HandlePlotMouse();
    DrawCells();

    // Draw sites as scatter points on top
    if (!sites.empty()) {
        std::vector<double> xs(sites.size()), ys(sites.size());
        for (std::size_t i = 0; i < sites.size(); ++i) {
            xs[i] = sites[i].x();
            ys[i] = sites[i].y();
        }
        ImPlot::SetNextMarkerStyle(ImPlotMarker_Circle, 5.0f, ImVec4(1.0f, 0.49f, 0.49f, 1.0f));
        ImPlot::PlotScatter("Voronoi Points", xs.data(), ys.data(), static_cast<int>(sites.size()));
    }

    // Record the plot size for the NEXT frame's zoom constraints (locks the setup).
    plot_px = ImPlot::GetPlotSize();

    ImPlot::EndPlot();
    if (fit_view_was_set) ImPlot::PopStyleVar();
}

void VoronoiUI::HandlePlotMouse() {
    if (!ImPlot::IsPlotHovered()) return;

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        if (sites.size() >= kMaxPoints) {
            ShowNotifications("Error", "Maximum number of points reached (1000).", 3000);
            return;
        }
        ImPlotPoint mouse = ImPlot::GetPlotMousePos();
        sites.emplace_back(mouse.x, mouse.y);
        cells_outdated = true;
    } else if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        if (!sites.empty()) {
            sites.pop_back();
            cells_outdated = true;
        }
    }
}

void VoronoiUI::DrawCells() {
    if (!show_cells || sites.empty()) return;

    // Get current plot limits
    ImPlotRect limits = ImPlot::GetPlotLimits();
    Box area{limits.X.Min, limits.Y.Min, limits.X.Max, limits.Y.Max};

    // Recompute cells if needed
    if (cells_outdated || area.min_x != cells_view.min_x ||
        area.min_y != cells_view.min_y ||
        area.max_x != cells_view.max_x ||
        area.max_y != cells_view.max_y) {
        cells = ComputeClippedCells(sites, area);
        cells_view = area;
        cells_outdated = false;

        // Colour the cells so neighbours never share a colour.
        std::vector<int> preferred(cells.size(), -1);
        for (std::size_t i = 0; i < cells.size(); ++i) {
            auto it = site_colour.find(std::make_pair(cells[i].site.x(), cells[i].site.y()));
            if (it != site_colour.end()) preferred[i] = it->second;
        }
        cell_colours = ColourCells(cells, static_cast<int>(kPalette.size()), preferred);

        // Rebuild site_colour so it keeps the entry of every site still in `sites`
        // (a cell panned out of view keeps its colour when it comes back), then sets
        // the current cells' entries to their new colours. Sites that were removed
        // (no longer in `sites`) are dropped.
        std::map<std::pair<double, double>, int> new_site_colour;
        for (const auto& p : sites) {
            auto it = site_colour.find(std::make_pair(p.x(), p.y()));
            if (it != site_colour.end()) {
                new_site_colour.emplace(std::make_pair(p.x(), p.y()), it->second);
            }
        }
        for (std::size_t i = 0; i < cells.size(); ++i) {
            new_site_colour[std::make_pair(cells[i].site.x(), cells[i].site.y())] = cell_colours[i];
        }
        site_colour = std::move(new_site_colour);
    }

    if (cells.empty()) return;

    ImDrawList* dl = ImPlot::GetPlotDrawList();
    ImPlot::PushPlotClipRect();

    // First pass: fills
    for (std::size_t i = 0; i < cells.size(); ++i) {
        const auto& cell = cells[i];
        if (cell.polygon.size() < 3) continue;
        std::vector<ImVec2> pts;
        pts.reserve(cell.polygon.size());
        for (const auto& p : cell.polygon) {
            ImVec2 px = ImPlot::PlotToPixels(p.x(), p.y());
            pts.push_back(px);
        }
        ImU32 col = kPalette[cell_colours[i] % static_cast<int>(kPalette.size())];
        dl->AddConvexPolyFilled(pts.data(), static_cast<int>(pts.size()), col);
    }

    // Second pass: outlines
    for (const auto& cell : cells) {
        if (cell.polygon.size() < 3) continue;
        std::vector<ImVec2> pts;
        pts.reserve(cell.polygon.size());
        for (const auto& p : cell.polygon) {
            ImVec2 px = ImPlot::PlotToPixels(p.x(), p.y());
            pts.push_back(px);
        }
        dl->AddPolyline(pts.data(), static_cast<int>(pts.size()),
                        IM_COL32(235, 235, 235, 255), ImDrawFlags_Closed, 1.5f);
    }

    ImPlot::PopPlotClipRect();
}

void VoronoiUI::RenderControls(float width, float height) {
    float btn_w = width * 0.6f;
    float btn_h = 40.0f;
    float x = (width - btn_w) * 0.5f;
    float y = 20.0f;
    float gap = 10.0f;

    // Draw
    ImGui::SetCursorPos(ImVec2(x, y));
    if (ImGui::Button("Draw", ImVec2(btn_w, btn_h))) {
        if (sites.empty()) {
            ShowNotifications("Error", "Please add at least one point to the diagram.", 3000);
        } else {
            show_cells = true;
            cells_outdated = true;
        }
    }
    y += btn_h + gap;

    // Save Diagram
    ImGui::SetCursorPos(ImVec2(x, y));
    if (ImGui::Button("Save Diagram", ImVec2(btn_w, btn_h))) {
        if (sites.empty()) {
            ShowNotifications("Error", "Please add at least one point to the diagram.", 3000);
        } else {
            SaveDiagram();
        }
    }
    y += btn_h + gap;

    // Load Diagram
    ImGui::SetCursorPos(ImVec2(x, y));
    if (ImGui::Button("Load Diagram", ImVec2(btn_w, btn_h))) {
        LoadDiagram();
    }
    y += btn_h + gap;

    // File path input
    ImGui::SetCursorPos(ImVec2(x, y));
    ImGui::Text("File:");
    y += ImGui::GetTextLineHeight() + 4;
    ImGui::SetCursorPos(ImVec2(x, y));
    ImGui::SetNextItemWidth(btn_w);
    ImGui::InputText("##file", file_path, sizeof(file_path));

    // Align Center at bottom
    float align_y = height - 60.0f;
    ImGui::SetCursorPos(ImVec2(x, align_y));
    if (ImGui::Button("Align Center", ImVec2(btn_w, btn_h))) {
        if (sites.empty()) {
            ShowNotifications("Error", "Please add at least one point to the diagram.", 3000);
        } else {
            fit_view = true;
        }
    }
}

void VoronoiUI::SaveDiagram() {
    if (SavePoints(file_path, sites)) {
        ShowNotifications("Saved", std::to_string(sites.size()) + " points to " + file_path, 3000);
    } else {
        ShowNotifications("Error", std::string("Could not write ") + file_path, 3000);
    }
}

bool VoronoiUI::LoadDiagram() {
    std::vector<Point_2> loaded;
    if (!LoadPoints(file_path, loaded)) {
        ShowNotifications("Error", std::string("Could not read points from ") + file_path, 3000);
        return false;
    }
    if (loaded.empty()) {
        ShowNotifications("Error", "File contains no points.", 3000);
        return false;
    }
    if (loaded.size() > kMaxPoints) {
        ShowNotifications("Error", "File contains too many points (max 1000).", 3000);
        return false;
    }

    sites = std::move(loaded);
    show_cells = true;
    cells_outdated = true;
    fit_view = true;

    ShowNotifications("Loaded", std::to_string(sites.size()) + " points from " + file_path, 3000);
    return true;
}
