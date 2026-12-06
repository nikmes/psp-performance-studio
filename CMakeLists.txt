cmake_minimum_required(VERSION 3.20)

project(
  psp_performance_studio
  VERSION 0.1.0
  DESCRIPTION "PSP Performance Studio"
  LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PSPSTUDIO_WERROR "Treat compiler warnings as errors" ON)

if(MSVC)
  add_compile_options(/W4)
  if(PSPSTUDIO_WERROR)
    add_compile_options(/WX)
  endif()
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
  if(PSPSTUDIO_WERROR)
    add_compile_options(-Werror)
  endif()
endif()

if(CMAKE_CROSSCOMPILING)
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "mips")
    set(PSPSTUDIO_TARGET "psp")
  elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "arm")
    set(PSPSTUDIO_TARGET "vita")
  else()
    set(PSPSTUDIO_TARGET "target")
  endif()
  message(STATUS "PSP Studio: cross-compiling for ${PSPSTUDIO_TARGET}")
else()
  set(PSPSTUDIO_TARGET "host")
  message(STATUS "PSP Studio: building for host")
endif()

add_subdirectory(core)

if(NOT CMAKE_CROSSCOMPILING)
  add_subdirectory(tools/cli)
  add_subdirectory(tools/usbmark)
  add_subdirectory(tools/trace-analyzer)
  add_subdirectory(tools/ui-parity)
  add_subdirectory(plugins/csv-export)

  find_package(Qt6 QUIET COMPONENTS Widgets)
  if(Qt6Widgets_FOUND)
    add_subdirectory(platform/linux)
  else()
    message(STATUS "Qt6 Widgets not found: front-end target skipped")
  endif()

  include(CTest)
  if(BUILD_TESTING)
    add_subdirectory(tests)
  endif()
endif()

set(CPACK_GENERATOR "TGZ")
set(CPACK_PACKAGE_NAME "psp-performance-studio")
set(CPACK_PACKAGE_VENDOR "PSP Performance Studio")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_FILE_NAME
    "psp-performance-studio-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
include(CPack)
