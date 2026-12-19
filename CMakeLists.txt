cmake_minimum_required(VERSION 3.16)
project(voronoi_ui
    VERSION 1.0.0
    DESCRIPTION "Interactive Voronoi diagram playground (Dear ImGui, ImPlot, CGAL)"
    HOMEPAGE_URL "https://github.com/CelilSincanli/voronoi_ui"
    LANGUAGES C CXX)

# The cells are recomputed every frame while panning; an unoptimised build is >10x slower.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(VORONOI_BUILD_TESTS "Build the geometry, colour and UI tests" OFF)

include(GNUInstallDirs)
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(CGAL REQUIRED)

set(THIRD_PARTY ${CMAKE_CURRENT_SOURCE_DIR}/include/third_parties)

# Geometry: clipped Voronoi cells, neighbour colouring, save/load.
add_library(voronoi_core STATIC src/voronoi.cpp)
target_include_directories(voronoi_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(voronoi_core PUBLIC CGAL::CGAL)

# The user interface, without main(), so the UI tests can drive it.
add_library(voronoi_app STATIC
    src/voronoi_ui.cpp
    src/diagram_screen.cpp
    ${THIRD_PARTY}/imgui/imgui.cpp
    ${THIRD_PARTY}/imgui/imgui_draw.cpp
    ${THIRD_PARTY}/imgui/imgui_tables.cpp
    ${THIRD_PARTY}/imgui/imgui_widgets.cpp
    ${THIRD_PARTY}/imgui/backends/imgui_impl_glfw.cpp
    ${THIRD_PARTY}/imgui/backends/imgui_impl_opengl3.cpp
    ${THIRD_PARTY}/implot/implot.cpp
    ${THIRD_PARTY}/implot/implot_items.cpp
)
target_include_directories(voronoi_app PUBLIC
    ${THIRD_PARTY}/imgui
    ${THIRD_PARTY}/imgui/backends
    ${THIRD_PARTY}/implot
    ${THIRD_PARTY}/stb
    ${CMAKE_CURRENT_SOURCE_DIR}/include/assets/icons
)
# Nasalization font in the source tree; packages fall back to DejaVu Sans (see FindFontFile).
target_compile_definitions(voronoi_app PRIVATE ASSET_PATH="${CMAKE_CURRENT_SOURCE_DIR}/include/assets/fonts")
target_link_libraries(voronoi_app PUBLIC voronoi_core glfw OpenGL::GL ${CMAKE_DL_LIBS} z)

add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE voronoi_app)

add_custom_target(valgrind
    COMMAND valgrind --leak-check=full --show-leak-kinds=all ./${PROJECT_NAME}
    DEPENDS ${PROJECT_NAME}
)

if(VORONOI_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ---- Install --------------------------------------------------------------------------
install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/voronoi_ui.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/voronoi_ui.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps)
install(FILES README.md LICENSE THIRD_PARTY_NOTICES.md CHANGELOG.md DESTINATION ${CMAKE_INSTALL_DOCDIR})
install(DIRECTORY examples/ DESTINATION ${CMAKE_INSTALL_DOCDIR}/examples)

# ---- Packages: cpack -G "DEB;TGZ" -----------------------------------------------------
set(CPACK_PACKAGE_NAME "voronoi-ui")
set(CPACK_PACKAGE_VENDOR "CelilSincanli")
set(CPACK_PACKAGE_CONTACT "CelilSincanli <CelilSincanli@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_HOMEPAGE_URL "${PROJECT_HOMEPAGE_URL}")
set(CPACK_PACKAGE_FILE_NAME "voronoi-ui-${PROJECT_VERSION}-linux-x86_64")
set(CPACK_STRIP_FILES ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION "science")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "fonts-dejavu-core")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
include(CPack)
