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

if(CONFIG_LILY58_HOST_OS)
  zephyr_include_directories(${CMAKE_CURRENT_LIST_DIR}/../include)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/host_os.c)
endif()

if(CONFIG_LILY58_OS_DETECT_USB)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/os_detect_usb.c)
  zephyr_link_libraries(-Wl,--wrap=usb_handle_bos)
endif()

if(CONFIG_LILY58_OS_DETECT_BLE)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/os_detect_ble.c)
  zephyr_link_libraries(-Wl,--wrap=bt_gatt_check_perm)
endif()

if(CONFIG_LILY58_HOST_OS_DISPLAY)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/host_os_display.c)
  target_include_directories(app PRIVATE ${APPLICATION_SOURCE_DIR}/boards/shields/nice_view/widgets)
  zephyr_link_libraries(-Wl,--wrap=zmk_widget_status_init)
endif()
