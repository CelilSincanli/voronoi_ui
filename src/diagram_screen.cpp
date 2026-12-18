#include "voronoi_ui.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <string>

namespace {

// Deterministic hue in [0,1) from site coordinates so a cell keeps its colour
// even when other sites are added or removed.
float SiteHue(const Point_2& p) {
    std::uint64_t h = std::hash<double>{}(p.x()) * 31 + std::hash<double>{}(p.y());
    h = (h ^ (h >> 32)) * 0x9E3779B97F4A7C15ull;  // spread nearby coordinates over all hues
    return static_cast<float>(h >> 54) / 1024.0f;
}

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
    ImPlot::SetupAxisZoomConstraints(ImAxis_X1, 1e-6, 2.0 * kMaxCoordinate);
    ImPlot::SetupAxisZoomConstraints(ImAxis_Y1, 1e-6, 2.0 * kMaxCoordinate);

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
    }

    if (cells.empty()) return;

    ImDrawList* dl = ImPlot::GetPlotDrawList();
    ImPlot::PushPlotClipRect();

    // First pass: fills
    for (const auto& cell : cells) {
        if (cell.polygon.size() < 3) continue;
        std::vector<ImVec2> pts;
        pts.reserve(cell.polygon.size());
        for (const auto& p : cell.polygon) {
            ImVec2 px = ImPlot::PlotToPixels(p.x(), p.y());
            pts.push_back(px);
        }
        float hue = SiteHue(cell.site);
        ImU32 col = ImU32(ImColor::HSV(hue, 0.55f, 0.65f, 0.55f));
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
