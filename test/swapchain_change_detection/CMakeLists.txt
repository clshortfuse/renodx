add_renodx_runtime_executable(swapchain_change_detection_tests tests.cpp version detours)
target_include_directories(swapchain_change_detection_tests SYSTEM PRIVATE
  ${RENODX_TEST_REPO_ROOT}/external/Detours/src
  ${RENODX_TEST_REPO_ROOT}/external/minhook/include
  ${RENODX_TEST_REPO_ROOT}/external/Streamline/include
)
add_dependencies(renodx_test_suites swapchain_change_detection_tests)

add_test(NAME swapchain_change_detection COMMAND swapchain_change_detection_tests)
set_tests_properties(swapchain_change_detection PROPERTIES
  LABELS "swapchain;change_detection;unit"
  TIMEOUT 30
)