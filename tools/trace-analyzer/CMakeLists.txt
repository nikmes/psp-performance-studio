add_executable(trace-analyzer main.cpp)

target_link_libraries(trace-analyzer PRIVATE pspstudio::core)

install(TARGETS trace-analyzer RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
