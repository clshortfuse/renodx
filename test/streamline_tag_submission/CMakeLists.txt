add_renodx_runtime_executable(streamline_tag_submission_tests tests.cpp version detours)
target_include_directories(streamline_tag_submission_tests SYSTEM PRIVATE
  ${RENODX_TEST_REPO_ROOT}/external/Detours/src
  ${RENODX_TEST_REPO_ROOT}/external/minhook/include
  ${RENODX_TEST_REPO_ROOT}/external/Streamline/include
)
add_dependencies(renodx_test_suites streamline_tag_submission_tests)

add_test(NAME streamline_tag_submission COMMAND streamline_tag_submission_tests)
set_tests_properties(streamline_tag_submission PROPERTIES LABELS "unit;streamline;dlss" TIMEOUT 30)
