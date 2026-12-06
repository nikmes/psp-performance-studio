cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain")
  else()
    message(FATAL_ERROR "VITASDK is not set")
  endif()
endif()

project(pspstudio_agent C CXX)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(VITA_APP_NAME "PSP Studio Agent")
set(VITA_TITLEID "PSPS00001")
set(VITA_VERSION "01.00")

add_executable(pspstudio_agent
  src/main.c
  src/session.cpp
  ../../../core/src/protocol/handshake.cpp)

target_include_directories(pspstudio_agent PRIVATE
  ../../../core/include
  ../../../core/src/protocol)

target_compile_definitions(pspstudio_agent PRIVATE
  PSPSTUDIO_AGENT_BACKEND_VERSION=0x00010000u)

target_link_libraries(pspstudio_agent SceIofilemgr_stub SceKernelModulemgr_stub SceLibKernel_stub)

vita_create_self(pspstudio_agent.self pspstudio_agent)
vita_create_vpk(pspstudio_agent.vpk ${VITA_TITLEID} pspstudio_agent.self
  VERSION ${VITA_VERSION}
  NAME ${VITA_APP_NAME}
  FILE sce_sys/icon0.png sce_sys/icon0.png
  FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
)
