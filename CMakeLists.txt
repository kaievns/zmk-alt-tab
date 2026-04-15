if(CONFIG_ZMK_BEHAVIOR_ALT_TAB)
  target_sources(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/behavior_alt_tab.c)
endif()
