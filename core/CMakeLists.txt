add_library(pspstudio_core STATIC src/version.cpp)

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
