if(RENODX_TARGET_ARCHITECTURE STREQUAL "x64")
  target_link_libraries(${ADDON} PRIVATE d3d12 renodx-nvngx-host)
endif()
