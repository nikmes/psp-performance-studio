if(NOT DEFINED ENV{PSPDEV})
  message(FATAL_ERROR "PSPDEV is not set. Source scripts/env-psp.sh before configuring.")
endif()

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR mips)

set(CMAKE_C_COMPILER   "$ENV{PSPDEV}/bin/psp-gcc")
set(CMAKE_CXX_COMPILER "$ENV{PSPDEV}/bin/psp-g++")
set(CMAKE_AR           "$ENV{PSPDEV}/bin/psp-ar")
set(CMAKE_RANLIB       "$ENV{PSPDEV}/bin/psp-ranlib")
set(CMAKE_OBJCOPY      "$ENV{PSPDEV}/bin/psp-objcopy")
set(CMAKE_SIZE         "$ENV{PSPDEV}/bin/psp-size")
set(CMAKE_STRIP        "$ENV{PSPDEV}/bin/psp-strip")

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
