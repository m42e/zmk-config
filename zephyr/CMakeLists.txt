if(CONFIG_SHIELD_LILY58CIRQUE_LEFT OR CONFIG_SHIELD_LILY58CIRQUE_RIGHT)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/check.c)
endif()

if(CONFIG_SHIELD_LILY58CIRQUE_RIGHT)
  target_sources(app PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/pinnacle_startup.c
    ${CMAKE_CURRENT_LIST_DIR}/pinnacle_poll.c)
  target_include_directories(app PRIVATE ${ZEPHYR_CIRQUE_INPUT_MODULE_MODULE_DIR}/drivers/input)
endif()

if(CONFIG_SHIELD_LILY58CIRQUE_RIGHT AND CONFIG_ZMK_USB_LOGGING)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/diagnostics.c)
  zephyr_link_libraries(-Wl,--wrap=zmk_split_peripheral_report_event)
endif()
