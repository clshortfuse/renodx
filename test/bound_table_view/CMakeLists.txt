add_renodx_runtime_addon(bound_table_view_addon addon.cpp)
add_renodx_runtime_executable(bound_table_view_app dx12_app.cpp d3d12 dxgi d3dcompiler)
add_dependencies(bound_table_view_app bound_table_view_addon renodx_test_reshade_runtime)
add_dependencies(renodx_test_suites bound_table_view_app)

add_test(NAME bound_table_view_d3d12 COMMAND ${CMAKE_COMMAND}
  -DAPP=$<TARGET_FILE:bound_table_view_app>
  -DADDON=$<TARGET_FILE:bound_table_view_addon>
  -DRESHADE=${RENODX_TEST_RESHADE_DLL}
  -P ${CMAKE_CURRENT_SOURCE_DIR}/run.cmake)
set_tests_properties(bound_table_view_d3d12 PROPERTIES LABELS "state;descriptor;runtime;d3d12" TIMEOUT 60)
