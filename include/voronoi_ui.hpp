#ifndef VORONOI_UI_HPP
#define VORONOI_UI_HPP

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <implot.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>
#include <array>
#include <chrono>
#include <map>
#include <utility>
#include <vector>
#include <algorithm>
#include <cassert>
#include <variant>

// Icon implementation
#include "dripicon_v2.h"

#include "voronoi.hpp"

class VoronoiUI {
public:
    VoronoiUI();
    ~VoronoiUI();

    bool Initialize();
    void Run();
    void Cleanup();

private:
    GLFWwindow* window;
    ImFont* mainFont;
    ImFont* headingFont;
    ImFont* iconFont;
    ImFont* iconFont2;
    
    struct Notification {
        std::string title;
        std::string text;
        std::chrono::steady_clock::time_point start_time;
        float duration;
    };
    
    static constexpr std::size_t kMaxPoints = 1000;

    std::vector<Point_2> sites;        // Points placed by the user, in the order they were added
    std::vector<VoronoiCell> cells;    // Cells of `sites`, clipped to `cells_view`
    Box cells_view{0, 0, 0, 0};        // Visible area that `cells` was computed for
    bool show_cells = false;           // Set by the Draw button
    bool cells_outdated = true;        // Set whenever `sites` changes
    bool fit_view = false;             // Asks the next frame to fit the axes to `sites`
    char file_path[256] = "voronoi_points.txt";

    std::vector<Notification> notifications;

    std::vector<int> cell_colours;                              // One palette index per cell
    std::map<std::pair<double, double>, int> site_colour;       // site (x,y) -> last palette index
    ImVec2 plot_px{0.0f, 0.0f};                                  // Plot size in pixels (previous frame)

    void RenderMainScreen();
    void RenderNewDiagramScreen();
    void RenderPlot(const ImVec2& size);
    void HandlePlotMouse();
    void DrawCells();
    void RenderControls(float width, float height);
    void SaveDiagram();
    bool LoadDiagram();
    void CustomizeImPlotInputMap();
    void ShowNotifications(const std::string& title, const std::string& text, float duration_ms);
    void RenderNotification();
    enum Screen { MAIN_SCREEN, NEW_DIAGRAM_SCREEN };
    Screen currentScreen;

    void SetWindowIcon(const std::string& iconPath);
    void RenderUI();
};

#endif // VORONOI_UI_HPP
