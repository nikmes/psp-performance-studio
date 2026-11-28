if(NOT DEFINED ENV{VITASDK})
  message(FATAL_ERROR "VITASDK is not set. Source scripts/env-vita.sh before configuring.")
endif()

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(CMAKE_C_COMPILER   "$ENV{VITASDK}/bin/arm-vita-eabi-gcc")
set(CMAKE_CXX_COMPILER "$ENV{VITASDK}/bin/arm-vita-eabi-g++")
set(CMAKE_AR           "$ENV{VITASDK}/bin/arm-vita-eabi-ar")
set(CMAKE_RANLIB       "$ENV{VITASDK}/bin/arm-vita-eabi-ranlib")
set(CMAKE_OBJCOPY      "$ENV{VITASDK}/bin/arm-vita-eabi-objcopy")
set(CMAKE_SIZE         "$ENV{VITASDK}/bin/arm-vita-eabi-size")
set(CMAKE_STRIP        "$ENV{VITASDK}/bin/arm-vita-eabi-strip")

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
