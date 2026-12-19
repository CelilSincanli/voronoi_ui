#include "voronoi_ui.hpp"
#include "stb_image.h"
#include <iostream>
#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace {

// Finds the UI font: $VORONOI_UI_FONT, then Nasalization in the source tree (ASSET_PATH),
// then DejaVu Sans from the system. The Nasalization licence does not allow redistribution,
// so release packages do not contain it and use DejaVu Sans (package fonts-dejavu-core).
// Returns an empty string if none of them exists.
std::string FindFontFile() {
    namespace fs = std::filesystem;
    std::vector<fs::path> candidates;
    if (const char* env = std::getenv("VORONOI_UI_FONT")) candidates.emplace_back(env);
    candidates.push_back(fs::path(ASSET_PATH) / "nasalization" / "nasalization rg.ttf");
    candidates.emplace_back("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    std::error_code ec;
    for (const fs::path& file : candidates) {
        if (fs::is_regular_file(file, ec)) return file.string();
    }
    return {};
}

}  // namespace

// Callback for GLFW errors
void glfw_error_callback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << std::endl;
}

VoronoiUI::VoronoiUI() : window(nullptr), mainFont(nullptr), headingFont(nullptr), iconFont(nullptr), iconFont2(nullptr), currentScreen(MAIN_SCREEN)  {}

VoronoiUI::~VoronoiUI() {
    Cleanup();
}

bool VoronoiUI::Initialize() {
    // Initialize GLFW
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return false;
    }

    // Set OpenGL version (3.3 Core)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create a GLFW window
    window = glfwCreateWindow(1280, 720, "Voronoi Diagram Playground", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    }

    // Set the application icon
    // SetWindowIcon("include/assets/images/voronoi_transparent.png");

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync

    // Initialize Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;

    // Set Dear ImGui style
    ImGui::StyleColorsDark();

    ImPlot::CreateContext(); 
    CustomizeImPlotInputMap();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
    // Load fonts
    const std::string fontFile = FindFontFile();
    if (fontFile.empty()) {
        std::cerr << "No UI font found; using the built-in font. "
                     "Install fonts-dejavu-core or set VORONOI_UI_FONT to a .ttf file." << std::endl;
        mainFont = io.Fonts->AddFontDefault();
        headingFont = mainFont;
    } else {
        mainFont = io.Fonts->AddFontFromFileTTF(fontFile.c_str(), 18.5f, NULL, io.Fonts->GetGlyphRangesDefault());
        headingFont = io.Fonts->AddFontFromFileTTF(fontFile.c_str(), 30.0f, NULL, io.Fonts->GetGlyphRangesDefault());
    }

    ImFontConfig fontConfig;
    fontConfig.PixelSnapH = true;
    fontConfig.FontDataOwnedByAtlas = false;
    static const ImWchar iconRanges[] = { 0xe000, 0xf8ff, 0 };
    iconFont = io.Fonts->AddFontFromMemoryCompressedTTF(dripiconfont_compressed_data, dripiconfont_compressed_size, 28.0f, &fontConfig, iconRanges);
    
    static const ImWchar iconRanges2[] = { 0x20, 0x7F, 0 };
    ImFontConfig icons_config;
    icons_config.MergeMode = false;
    icons_config.PixelSnapH = true;
    iconFont2 = io.Fonts->AddFontFromMemoryCompressedTTF(dripiconfont_compressed_data, dripiconfont_compressed_size, 28.0f, &icons_config, iconRanges2);

    return true;
}

void VoronoiUI::SetWindowIcon(const std::string& iconPath) {
    int width, height, channels;
    unsigned char* pixels = stbi_load(iconPath.c_str(), &width, &height, &channels, 4);
    if (pixels) {
        GLFWimage image;
        image.width = width;
        image.height = height;
        image.pixels = pixels;
        glfwSetWindowIcon(window, 1, &image);
        stbi_image_free(pixels);
    } else {
        std::cerr << "Failed to load icon: " << iconPath << std::endl;
    }
}

void VoronoiUI::Run() {
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        RenderUI();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }
}

void VoronoiUI::RenderUI() {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("Voronoi Diagram Playground", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus);

    if (currentScreen == MAIN_SCREEN) {
        RenderMainScreen();
    } else if (currentScreen == NEW_DIAGRAM_SCREEN) {
        RenderNewDiagramScreen();
    }

    ImGui::End();

    RenderNotification();
}

void VoronoiUI::RenderMainScreen() {

    ImVec2 window_size = ImGui::GetContentRegionAvail();
    ImGui::PushFont(headingFont);
    ImVec2 text_size = ImGui::CalcTextSize("Voronoi Diagram Playground");
    ImGui::PopFont();
    ImGui::PushFont(iconFont);
    ImVec2 icon_size = ImGui::CalcTextSize(u8"\uE016");
    ImGui::PopFont();

    float total_text_width = text_size.x + icon_size.x + 5.0f;
    float button_width = 200.0f;
    float button_height = 40.0f;
    float spacing = 20.0f;

    float total_height = text_size.y + spacing + button_height + spacing + button_height;
    float start_y = (window_size.y - total_height) * 0.5f;
    float text_x = (window_size.x - total_text_width) * 0.5f;

    ImGui::SetCursorPos(ImVec2(text_x, start_y));
    ImGui::PushFont(headingFont);
    ImGui::Text("Voronoi Diagram Playground");
    ImGui::PopFont();
    ImGui::SameLine();
    ImGui::PushFont(iconFont);
    ImGui::Text("%s", u8"\uE016");
    ImGui::PopFont();

    start_y += text_size.y + spacing;

    float button_x = (window_size.x - button_width) * 0.5f;
    
    ImGui::SetCursorPos(ImVec2(button_x, start_y));
    ImGui::PushFont(iconFont);
    ImGui::Text("%s", u8"\uE03F");
    ImGui::PopFont();
    ImGui::SameLine();
    
    if (ImGui::Button("Create Diagram", ImVec2(button_width, button_height))) {
        currentScreen = NEW_DIAGRAM_SCREEN;
    }

    start_y += button_height + spacing;

    ImGui::SetCursorPos(ImVec2(button_x, start_y));
    ImGui::PushFont(iconFont);
    ImGui::Text("%s", u8"\uE055"); 
    ImGui::PopFont();
    ImGui::SameLine();

    if (ImGui::Button("Load Diagram", ImVec2(button_width, button_height))) {
        if (LoadDiagram()) {
            currentScreen = NEW_DIAGRAM_SCREEN;
        }
    }
}

void VoronoiUI::CustomizeImPlotInputMap() {
    ImPlotInputMap& inputMap = ImPlot::GetInputMap();

    inputMap.Pan = ImGuiMouseButton_Middle;
    inputMap.PanMod = 0;

    inputMap.Select = ImGuiMouseButton_Right;
    inputMap.SelectMod = 0;

    // Fit on middle double-click: left clicks place points, often in quick succession.
    inputMap.Fit = ImGuiMouseButton_Middle;

}

void VoronoiUI::ShowNotifications(const std::string& title, const std::string& text, float duration_ms) {
    Notification notification;
    notification.title = title;
    notification.text = text;
    notification.duration = duration_ms / 1000.0f;
    notification.start_time = std::chrono::steady_clock::now();
    notifications.push_back(notification);
}

void VoronoiUI::RenderNotification() {
    const auto now = std::chrono::steady_clock::now();
    notifications.erase(std::remove_if(notifications.begin(), notifications.end(),
        [&](const Notification& n) {
            return std::chrono::duration<float>(now - n.start_time).count() > n.duration;
        }),
        notifications.end());
    if (notifications.empty()) {
        return;
    }

    // Above the "Align Center" button, growing upwards. NoInputs lets clicks through.
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(screen.x - 10, screen.y - 95), ImGuiCond_Always, ImVec2(1.0f, 1.0f));
    ImGui::SetNextWindowSize(ImVec2(240, 0), ImGuiCond_Always);
    ImGui::Begin("Notification", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                          ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings |
                                          ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing);
    for (const Notification& notification : notifications) {
        ImGui::TextUnformatted(notification.title.c_str());
        ImGui::Separator();
        ImGui::TextWrapped("%s", notification.text.c_str());
        ImGui::Spacing();
    }
    ImGui::End();
}

void VoronoiUI::Cleanup() {
    if (window) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        window = nullptr;
    }
}