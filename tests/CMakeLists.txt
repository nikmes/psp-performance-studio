add_executable(pspstudio_tests version_test.cpp)

target_link_libraries(pspstudio_tests PRIVATE pspstudio::core)

target_include_directories(
  pspstudio_tests
  PRIVATE
    ${PROJECT_SOURCE_DIR}/third_party
)

add_test(NAME pspstudio-version COMMAND pspstudio_tests)
