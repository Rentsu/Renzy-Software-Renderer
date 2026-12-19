cmake_minimum_required(VERSION 3.16)
project(RenzySoftwareRenderer VERSION 0.7.0 LANGUAGES CXX)

find_package(Threads REQUIRED)
add_library(renzy_renderer
    src/math.cpp
    src/framebuffer.cpp
    src/rasterizer.cpp
    src/mesh.cpp
    src/lighting.cpp
)
target_link_libraries(renzy_renderer PUBLIC Threads::Threads)
target_include_directories(renzy_renderer PUBLIC include)
target_compile_features(renzy_renderer PUBLIC cxx_std_17)
set_target_properties(renzy_renderer PROPERTIES CXX_EXTENSIONS OFF)

add_executable(renzy_cube examples/cube.cpp)
target_link_libraries(renzy_cube PRIVATE renzy_renderer)

enable_testing()
add_executable(renderer_tests tests/renderer_tests.cpp)
target_link_libraries(renderer_tests PRIVATE renzy_renderer)
add_test(NAME renderer_tests COMMAND renderer_tests)
add_executable(mesh_tests tests/mesh_tests.cpp)
target_link_libraries(mesh_tests PRIVATE renzy_renderer)
add_test(NAME mesh_tests COMMAND mesh_tests)
add_executable(renzy_textured examples/textured.cpp)
target_link_libraries(renzy_textured PRIVATE renzy_renderer)
add_executable(lighting_tests tests/lighting_tests.cpp)
target_link_libraries(lighting_tests PRIVATE renzy_renderer)
add_test(NAME lighting_tests COMMAND lighting_tests)
add_executable(renzy_lit examples/lit.cpp)
target_link_libraries(renzy_lit PRIVATE renzy_renderer)

add_executable(batch_tests tests/batch_tests.cpp)
target_link_libraries(batch_tests PRIVATE renzy_renderer)
add_test(NAME batch_tests COMMAND batch_tests)
add_executable(viewer_tests tests/viewer_tests.cpp)
target_link_libraries(viewer_tests PRIVATE renzy_renderer)
add_test(NAME viewer_tests COMMAND viewer_tests ${CMAKE_CURRENT_SOURCE_DIR}/assets/cube.obj ${CMAKE_CURRENT_SOURCE_DIR}/assets/checker.ppm)

add_executable(web_bridge_tests web/bridge.cpp web/test_bridge.cpp)
target_link_libraries(web_bridge_tests PRIVATE renzy_renderer)
add_test(NAME web_bridge_tests COMMAND web_bridge_tests)
set_tests_properties(web_bridge_tests PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
