add_executable(
  pspstudio_tests
  version_test.cpp
  usbmark_options_test.cpp
  usbmark_result_test.cpp
  protocol_frame_test.cpp
  protocol_payload_test.cpp
  protocol_handshake_test.cpp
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
  widgets_test.cpp
  usb_budget_test.cpp
  live_session_test.cpp
)

target_link_libraries(pspstudio_tests PRIVATE pspstudio::core usbmark_options)

target_include_directories(
  pspstudio_tests
  PRIVATE
    ${PROJECT_SOURCE_DIR}/third_party
)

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
