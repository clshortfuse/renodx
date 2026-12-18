if(RENODX_TARGET_ARCHITECTURE STREQUAL "x64")
  target_link_libraries(${ADDON} PRIVATE renodx-nvngx-host)
endif()
