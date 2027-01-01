# Patch a build-local copy of the pinned driver. Other builds share the
# west checkout, so never modify it in place.
set(pinnacle_dir "${ZEPHYR_CIRQUE_INPUT_MODULE_MODULE_DIR}/drivers/input")
set(original "${pinnacle_dir}/input_pinnacle.c")
set(patched "${CMAKE_CURRENT_BINARY_DIR}/input_pinnacle.c")
set(delta "${CMAKE_CURRENT_LIST_DIR}/softtap.patch")
find_package(Git REQUIRED)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${original}" "${delta}")
configure_file("${original}" "${patched}" COPYONLY)
# Limit Git discovery to the build directory, including for in-tree builds.
execute_process(
  COMMAND ${CMAKE_COMMAND} -E env "GIT_CEILING_DIRECTORIES=${CMAKE_CURRENT_BINARY_DIR}"
          "${GIT_EXECUTABLE}" apply --no-index -p0 "${delta}"
  WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
  RESULT_VARIABLE patch_result)
file(READ "${patched}" patched_source)
if(NOT patch_result EQUAL 0 OR NOT patched_source MATCHES "SOFTTAP up")
  message(FATAL_ERROR "Cannot apply SoftTap patch to the pinned Cirque driver")
endif()
set_source_files_properties("${original}" TARGET_DIRECTORY drivers__input
  PROPERTIES HEADER_FILE_ONLY TRUE)
target_include_directories(drivers__input PRIVATE "${pinnacle_dir}")
target_sources(drivers__input PRIVATE "${patched}")
