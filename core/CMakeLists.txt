add_library(
  pspstudio_core
  STATIC
    src/version.cpp
    src/protocol/crc32c.cpp
    src/protocol/frame.cpp
    src/protocol/payload.cpp
    src/protocol/handshake.cpp
    src/protocol/session_files.cpp
    src/protocol/session_meta.cpp
    src/trace/trace.cpp
    src/trace/live_import.cpp
    src/trace/retention.cpp
    src/trace/samples.cpp
    src/trace/frame_times.cpp
    src/trace/timeline.cpp
    src/counters/counters.cpp
    src/ge/list_file.cpp
    src/mem/report.cpp
    src/analysis/frames.cpp
    src/analysis/timeline_join.cpp
    src/analysis/usb.cpp
    src/analysis/recording.cpp
    src/analysis/bench_results.cpp
    src/transport/live_session.cpp
    src/ui/presentation.cpp
    src/ui/screen_source.cpp
    src/ui/widgets.cpp
    src/sim/simulator.cpp
    src/symbols/elf.cpp
)

add_library(pspstudio::core ALIAS pspstudio_core)

add_library(pspstudio_capi STATIC src/capi/pspstudio.cpp)
target_link_libraries(pspstudio_capi PUBLIC pspstudio_core)
target_include_directories(pspstudio_capi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
add_library(pspstudio::capi ALIAS pspstudio_capi)

# Plugins link the static libraries into their own shared object, so both
# must be position independent.
set_target_properties(
  pspstudio_core pspstudio_capi
  PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(pspstudio_plugin STATIC src/plugin/plugin.cpp)
target_link_libraries(pspstudio_plugin PUBLIC pspstudio::capi)
target_link_libraries(pspstudio_plugin PRIVATE ${CMAKE_DL_LIBS})
add_library(pspstudio::plugin ALIAS pspstudio_plugin)

target_include_directories(
  pspstudio_core
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

include(GNUInstallDirs)
install(TARGETS pspstudio_core pspstudio_capi
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

target_compile_definitions(
  pspstudio_core
  PUBLIC
    PSPSTUDIO_TARGET="${PSPSTUDIO_TARGET}"
)
