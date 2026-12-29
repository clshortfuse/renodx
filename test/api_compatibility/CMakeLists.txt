add_renodx_runtime_executable(api_compatibility_tests tests.cpp)
add_dependencies(renodx_test_suites api_compatibility_tests)

add_test(NAME api_compatibility COMMAND api_compatibility_tests)
set_tests_properties(api_compatibility PROPERTIES
  LABELS "compatibility;main;initial_pr"
)

add_renodx_runtime_executable(hudless_output_tests hudless_output.cpp detours)
add_dependencies(hudless_output_tests renodx-mod-streamline-shaders)
target_include_directories(hudless_output_tests SYSTEM PRIVATE
  ${RENODX_TEST_REPO_ROOT}/external/Detours/include
  ${RENODX_TEST_REPO_ROOT}/external/minhook/include
  ${RENODX_TEST_REPO_ROOT}/external/reshade/include
  ${RENODX_TEST_REPO_ROOT}/external/DLSS/include
  ${RENODX_TEST_REPO_ROOT}/external/Streamline/include
  ${CMAKE_BINARY_DIR}/renodx-mod-streamline.include
)
add_dependencies(renodx_test_suites hudless_output_tests)
add_test(NAME hudless_output COMMAND hudless_output_tests)
set_tests_properties(hudless_output PROPERTIES LABELS "unit;streamline;output")
