# Makes shaders.gen.hpp again when shaders.hlsl changed. It compares the contents and not the file times, because git
# does not keep those. So only someone who changes a shader needs Microsoft's shader compiler.
# Use: cmake -D ROOT=... -D BUILDER=... -D SOURCE=... -D MADE=... -P shaders.cmake
set(DXC_URL https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.10.2611/dxc_2026_11_26.zip)
set(DXC_SHA256 c3a3a2ae487b80907671eb2b141749a875fe316f50de228d1bf20eb96374f113)

file(READ "${SOURCE}" text)
file(READ "${ROOT}/game/tools/build_shaders.cpp" builder)
string(REPLACE "\r\n" "\n" text "${text}${builder}")
string(SHA256 hash "${text}")
if(EXISTS "${MADE}")
  file(STRINGS "${MADE}" old LIMIT_COUNT 1)
  if(old STREQUAL "// Source: ${hash}" AND NOT FORCE)
    return()
  endif()
endif()

set(compiler "${ROOT}/tools/dxc/bin/x64/dxcompiler.dll")
if(NOT EXISTS "${compiler}")
  message(STATUS "Downloading the shader compiler from Microsoft (33 MB)")
  file(DOWNLOAD "${DXC_URL}" "${ROOT}/tools/dxc.zip" EXPECTED_HASH SHA256=${DXC_SHA256})
  file(ARCHIVE_EXTRACT INPUT "${ROOT}/tools/dxc.zip" DESTINATION "${ROOT}/tools/dxc")
  file(REMOVE "${ROOT}/tools/dxc.zip")
endif()
execute_process(COMMAND "${BUILDER}" "${compiler}" "${SOURCE}" "${MADE}" ${hash} COMMAND_ERROR_IS_FATAL ANY)
