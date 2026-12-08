cmake_minimum_required(VERSION 3.27)
project(devkit_panel_test LANGUAGES CXX)
enable_testing()

# Keep the instrumented entry point in a separate build, never in a shippable addon.
add_subdirectory(../.. renodx EXCLUDE_FROM_ALL)
get_target_property(sources devkit SOURCES)
cmake_path(SET addon NORMALIZE "${CMAKE_CURRENT_SOURCE_DIR}/../../src/addons/devkit/addon.cpp")
list(REMOVE_ITEM sources "${addon}")
set_property(TARGET devkit PROPERTY SOURCES ${sources} "${CMAKE_CURRENT_SOURCE_DIR}/fixture.cpp")
set_target_properties(devkit PROPERTIES OUTPUT_NAME devkit-panel-test)

add_executable(panel_host host.cpp)
target_compile_features(panel_host PRIVATE cxx_std_20)
target_link_libraries(panel_host PRIVATE d3d11)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(RESHADE_DLL "" CACHE FILEPATH "ReShade 6.8.0 x64 add-on runtime")
add_test(NAME devkit_panel_d3d11 COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/run.py"
  "$<TARGET_FILE:panel_host>" "$<TARGET_FILE:devkit>" "${RESHADE_DLL}")
