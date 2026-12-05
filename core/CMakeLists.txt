add_library(
  pspstudio_core
  STATIC
    src/version.cpp
    src/protocol/crc32c.cpp
    src/protocol/frame.cpp
    src/protocol/payload.cpp
    src/protocol/handshake.cpp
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
    src/ui/widgets.cpp
    src/sim/simulator.cpp
    src/symbols/elf.cpp
)

add_library(pspstudio::core ALIAS pspstudio_core)

target_include_directories(
  pspstudio_core
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(
  pspstudio_core
  PUBLIC
    PSPSTUDIO_TARGET="${PSPSTUDIO_TARGET}"
)
