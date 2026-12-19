add_executable(geometry_test geometry_test.cpp)
target_link_libraries(geometry_test PRIVATE voronoi_core)
add_test(NAME geometry COMMAND geometry_test ${CMAKE_CURRENT_BINARY_DIR})

add_executable(colours_test colours_test.cpp)
target_link_libraries(colours_test PRIVATE voronoi_core)
add_test(NAME colours COMMAND colours_test)

# Needs an X display (xvfb-run on CI).
add_executable(ui_test ui_test.cpp)
target_link_libraries(ui_test PRIVATE voronoi_app)
add_test(NAME ui COMMAND ui_test ${CMAKE_CURRENT_BINARY_DIR})
