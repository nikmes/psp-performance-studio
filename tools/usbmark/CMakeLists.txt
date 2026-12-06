add_library(usbmark_options STATIC options.cpp result.cpp runner.cpp sha256.cpp)

target_include_directories(
  usbmark_options
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(usbmark_options PRIVATE pspstudio::core)

add_executable(usbmark main.cpp)

target_link_libraries(usbmark PRIVATE usbmark_options pspstudio::core)

install(TARGETS usbmark RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
