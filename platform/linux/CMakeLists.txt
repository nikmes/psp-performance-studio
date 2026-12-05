add_executable(psp-studio-ui main.cpp)
target_link_libraries(psp-studio-ui PRIVATE pspstudio::core Qt6::Widgets)
target_compile_features(psp-studio-ui PRIVATE cxx_std_20)
install(TARGETS psp-studio-ui RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
