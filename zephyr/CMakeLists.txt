if(CONFIG_SHIELD_LILY58CIRQUE_LEFT OR CONFIG_SHIELD_LILY58CIRQUE_RIGHT)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/check.c)
endif()

if(CONFIG_SHIELD_LILY58CIRQUE_RIGHT)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/pinnacle_startup.c)
  target_include_directories(app PRIVATE ${ZEPHYR_CIRQUE_INPUT_MODULE_MODULE_DIR}/drivers/input)
  # Production uses the Pinnacle DR interrupt. Polling remains opt-in for
  # diagnostics on boards where the interrupt line cannot be used.
  if(LILY58CIRQUE_ENABLE_POLLING)
    target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/pinnacle_poll.c)
  endif()
endif()

if(CONFIG_SHIELD_LILY58CIRQUE_RIGHT AND CONFIG_ZMK_USB_LOGGING)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/diagnostics.c)
  if(LILY58CIRQUE_DR_TEST AND LILY58CIRQUE_ENABLE_POLLING)
    target_compile_definitions(app PRIVATE LILY58CIRQUE_DR_TEST)
    target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/dr_test.c)
  endif()
  zephyr_link_libraries(-Wl,--wrap=zmk_split_peripheral_report_event)
endif()
