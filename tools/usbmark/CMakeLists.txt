add_library(usbmark_options STATIC options.cpp)

target_include_directories(
  usbmark_options
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(usbmark main.cpp)

target_link_libraries(usbmark PRIVATE usbmark_options pspstudio::core)
