if(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  zephyr_library_include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../layer_sync/include)
  zephyr_library_sources(${CMAKE_CURRENT_SOURCE_DIR}/../layer_sync/lsync_central.c)
endif()
