# Compiles with the zig compiler, which brings everything a Windows program needs in one folder.
# The target is written out, so the game runs on every 64 bit PC and not only on ones like the builder's.
include("${CMAKE_CURRENT_LIST_DIR}/zig_version.cmake")
set(ZIG "${CMAKE_CURRENT_LIST_DIR}/../tools/zig/zig.exe" CACHE FILEPATH "The zig compiler")
cmake_path(NORMAL_PATH ZIG)
if(NOT EXISTS "${ZIG}")
  message(FATAL_ERROR "The compiler is missing: ${ZIG}\nRun setup.bat to download it.")
endif()
execute_process(COMMAND "${ZIG}" version OUTPUT_VARIABLE found OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT found STREQUAL ZIG_VERSION)
  message(FATAL_ERROR "This is zig ${found}, but the game is built with ${ZIG_VERSION}. Move tools/zig away and run setup.bat.")
endif()

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)
set(CMAKE_CXX_COMPILER "${ZIG}" c++)
set(CMAKE_CXX_COMPILER_TARGET x86_64-windows-gnu)
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES ZIG)
