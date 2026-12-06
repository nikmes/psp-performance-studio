add_executable(psp-studio-cli main.cpp)

target_link_libraries(psp-studio-cli PRIVATE pspstudio::core)

set_target_properties(
  psp-studio-cli
  PROPERTIES
    OUTPUT_NAME psp-studio-cli
)

install(TARGETS psp-studio-cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
