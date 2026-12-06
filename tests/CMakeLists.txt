add_executable(
  pspstudio_tests
  version_test.cpp
  usbmark_options_test.cpp
  usbmark_result_test.cpp
  protocol_frame_test.cpp
  protocol_payload_test.cpp
  protocol_handshake_test.cpp
  protocol_session_files_test.cpp
  protocol_session_meta_test.cpp
  trace_roundtrip_test.cpp
  simulator_test.cpp
  live_import_test.cpp
  retention_test.cpp
  symbols_test.cpp
  counters_test.cpp
  frame_times_test.cpp
  timeline_test.cpp
  ge_list_file_test.cpp
  mem_report_test.cpp
  presentation_test.cpp
  screen_source_test.cpp
  widgets_test.cpp
  usb_budget_test.cpp
  live_session_test.cpp
  plugin_host_test.cpp
)

target_link_libraries(pspstudio_tests PRIVATE pspstudio::core pspstudio::plugin usbmark_options)

foreach(plugin_target test_plugin_ok test_plugin_wrong_abi test_plugin_missing_run)
  string(REPLACE "test_" "" plugin_file ${plugin_target})
  add_library(${plugin_target} MODULE plugins/${plugin_file}.cpp)
  target_include_directories(${plugin_target} PRIVATE ${PROJECT_SOURCE_DIR}/core/include)
  target_compile_definitions(${plugin_target} PRIVATE PSP_PLUGIN_BUILD)
endforeach()

add_dependencies(
  pspstudio_tests
  test_plugin_ok
  test_plugin_wrong_abi
  test_plugin_missing_run)

target_compile_definitions(
  pspstudio_tests
  PRIVATE
    TEST_PLUGIN_OK="$<TARGET_FILE:test_plugin_ok>"
    TEST_PLUGIN_WRONG_ABI="$<TARGET_FILE:test_plugin_wrong_abi>"
    TEST_PLUGIN_MISSING_RUN="$<TARGET_FILE:test_plugin_missing_run>")

target_include_directories(
  pspstudio_tests
  PRIVATE
    ${PROJECT_SOURCE_DIR}/third_party
)

target_compile_definitions(
  pspstudio_tests
  PRIVATE
    TEST_VITA_FIXTURE_DIR="${PROJECT_SOURCE_DIR}/tests/fixtures/vita")

add_test(NAME pspstudio-version COMMAND pspstudio_tests)

add_executable(capi_consumer capi_consumer.c)
set_target_properties(
  capi_consumer
  PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS ON
    LINKER_LANGUAGE CXX)
target_link_libraries(capi_consumer PRIVATE pspstudio::capi)
add_test(
  NAME capi-consumer
  COMMAND capi_consumer
    ${PROJECT_SOURCE_DIR}/tests/fixtures/ui/frames.txt
    ${PROJECT_SOURCE_DIR}/tests/fixtures/ui/counters.txt
    ${PROJECT_SOURCE_DIR}/tests/fixtures/ui/memory.txt
    ${PROJECT_SOURCE_DIR}/tests/fixtures/bench
    ${PROJECT_SOURCE_DIR}/tests/fixtures/baseline)

add_executable(plugin-host plugin_host_main.cpp)
target_link_libraries(plugin-host PRIVATE pspstudio::plugin)
add_dependencies(plugin-host csv-export)

add_test(
  NAME plugin-host
  COMMAND plugin-host
    $<TARGET_FILE:csv-export>
    ${PROJECT_SOURCE_DIR}/tests/fixtures/ui/counters.txt
    ${CMAKE_CURRENT_BINARY_DIR}/plugin-host-out)
