set(RENODX_DXC_MIN_VERSION "1.9.2602")
set(RENODX_SLANG_MIN_VERSION "2026.14.1")
set(RENODX_GLSLANG_MIN_VERSION "16.5.0")
set(RENODX_SPIRV_TOOLS_MIN_VERSION "2026.4")
set(RENODX_THREEDMIGOTO_MIN_VERSION "1.3.16")
set(RENODX_STREAMLINE_MIN_VERSION "2.14.16")

# Exact versions reported by the managed release packages. DXC's package tag
# omits the final component reported by dxc.exe.
set(RENODX_DXC_EXACT_VERSION "1.9.2602.17")
set(RENODX_SLANG_EXACT_VERSION "2026.14.1")
set(RENODX_GLSLANG_EXACT_VERSION "16.5.0")
set(RENODX_SPIRV_TOOLS_EXACT_VERSION "2026.4")
set(RENODX_SPIRV_TOOLS_VERSION_REGEX "SPIRV-Tools v([0-9]+\\.[0-9]+)")

set(RENODX_DXC_VERSION_REGEX
  "dxcompiler\\.dll:.* - ([0-9]+\\.[0-9]+\\.[0-9]+(\\.[0-9]+)?)")
set(RENODX_SLANG_VERSION_REGEX
  "([0-9]+\\.[0-9]+\\.[0-9]+(\\.[0-9]+)?)")
set(RENODX_GLSLANG_VERSION_REGEX
  "Glslang Version: [0-9]+:([0-9]+\\.[0-9]+\\.[0-9]+(\\.[0-9]+)?)")

function(renodx_check_tool_version TOOL_NAME TOOL_PATH MIN_VERSION EXACT_VERSION VERSION_REGEX)
  execute_process(
    COMMAND "${TOOL_PATH}" ${ARGN}
    RESULT_VARIABLE TOOL_VERSION_RESULT
    OUTPUT_VARIABLE TOOL_VERSION_STDOUT
    ERROR_VARIABLE TOOL_VERSION_STDERR)

  if(NOT TOOL_VERSION_RESULT EQUAL 0)
    if(RENODX_REQUIRE_EXACT_TOOL_VERSIONS)
      message(FATAL_ERROR "Failed to query ${TOOL_NAME} version from ${TOOL_PATH}")
    endif()
    message(WARNING "Failed to query ${TOOL_NAME} version from ${TOOL_PATH}")
    return()
  endif()

  string(REGEX MATCH "${VERSION_REGEX}" TOOL_VERSION_MATCH "${TOOL_VERSION_STDOUT}\n${TOOL_VERSION_STDERR}")
  if(NOT TOOL_VERSION_MATCH)
    if(RENODX_REQUIRE_EXACT_TOOL_VERSIONS)
      message(FATAL_ERROR "Could not parse ${TOOL_NAME} version from ${TOOL_PATH}")
    endif()
    message(WARNING "Could not parse ${TOOL_NAME} version from ${TOOL_PATH}")
    return()
  endif()

  set(TOOL_VERSION "${CMAKE_MATCH_1}")
  if(RENODX_REQUIRE_EXACT_TOOL_VERSIONS AND NOT TOOL_VERSION VERSION_EQUAL EXACT_VERSION)
    message(FATAL_ERROR
      "${TOOL_NAME} ${TOOL_VERSION} does not match required release version ${EXACT_VERSION}: ${TOOL_PATH}")
  endif()

  if(TOOL_VERSION VERSION_LESS MIN_VERSION)
    message(WARNING
      "${TOOL_NAME} ${TOOL_VERSION} is older than the recommended minimum ${MIN_VERSION}: ${TOOL_PATH}\n"
      "Run scripts/setup-dev-env.ps1 -Update to install the configured tool versions.")
    return()
  endif()

  message(STATUS "${TOOL_NAME}: ${TOOL_VERSION} (minimum ${MIN_VERSION})")
endfunction()

if("${CMAKE_SCRIPT_MODE_FILE}" STREQUAL "${CMAKE_CURRENT_LIST_FILE}")
  foreach(TOOL_NAME IN ITEMS DXC SLANG GLSLANG SPIRV_TOOLS THREEDMIGOTO STREAMLINE)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E echo
      "RENODX_${TOOL_NAME}_MIN_VERSION=${RENODX_${TOOL_NAME}_MIN_VERSION}")
  endforeach()
endif()