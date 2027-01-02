cmake_minimum_required(VERSION 3.25)
# The version of the game. Nothing else in the project writes it down.
project(ProjectRide VERSION 0.31.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_FLAGS_RELEASE "-O2")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
add_compile_options(-Wall -Wextra -fms-extensions)
include_directories("${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/game")

# What the exe says about itself. Between two releases it also names the commit: 0.31.0+1a2b3c4.
find_package(Git QUIET)
set(PRODUCT_VERSION "${PROJECT_VERSION}")
if(GIT_FOUND)
  execute_process(COMMAND "${GIT_EXECUTABLE}" describe --exact-match --match "v${PROJECT_VERSION}" HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" RESULT_VARIABLE between OUTPUT_QUIET ERROR_QUIET)
  execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --short=7 HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE commit OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(between AND commit)
    string(APPEND PRODUCT_VERSION "+${commit}")
  endif()
  if(EXISTS "${CMAKE_SOURCE_DIR}/.git/logs/HEAD")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/.git/logs/HEAD")
  endif()
endif()

# The physics: no window, no picture, no sound.
add_library(physics OBJECT native/physics.cpp native/road.cpp native/crash.cpp native/traffic.cpp)

# The rules of the ride. They know nothing about Windows either.
add_library(rules OBJECT game/play/settings.cpp game/play/keys.cpp game/play/controls.cpp game/play/pad.cpp game/play/corners.cpp game/play/ride.cpp)

# The programs for the graphics card.
set(SHADERS "${CMAKE_SOURCE_DIR}/game/render/shaders.hlsl")
set(SHADERS_MADE "${CMAKE_SOURCE_DIR}/game/render/shaders.gen.hpp")
add_executable(build_shaders game/tools/build_shaders.cpp)
target_link_libraries(build_shaders PRIVATE ole32)
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/shaders.stamp"
  COMMAND "${CMAKE_COMMAND}" -D "ROOT=${CMAKE_SOURCE_DIR}" -D "BUILDER=$<TARGET_FILE:build_shaders>" -D "SOURCE=${SHADERS}" -D "MADE=${SHADERS_MADE}"
    -P "${CMAKE_SOURCE_DIR}/cmake/shaders.cmake"
  COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_BINARY_DIR}/shaders.stamp"
  BYPRODUCTS "${SHADERS_MADE}"
  DEPENDS "${SHADERS}" cmake/shaders.cmake build_shaders VERBATIM)
add_custom_target(shaders DEPENDS "${CMAKE_BINARY_DIR}/shaders.stamp")

# The icon and the version of the exe.
# The models made in Blender are in the exe too.
file(GLOB MESHES CONFIGURE_DEPENDS models/*.mesh)
set(MODELS "")
foreach(mesh ${MESHES})
  cmake_path(GET mesh STEM name)
  string(APPEND MODELS "${name} 10 \"${mesh}\"\n")
endforeach()
file(GLOB SURFACES CONFIGURE_DEPENDS models/surfaces/*.png)
foreach(surface ${SURFACES})
  cmake_path(GET surface STEM name)
  string(APPEND MODELS "surface_${name} 10 \"${surface}\"\n")
endforeach()
configure_file(game/app.rc.in app.rc @ONLY)
configure_file(game/version.cpp.in version.cpp @ONLY)
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/app.res"
  COMMAND "${ZIG}" rc /:auto-includes none -- "${CMAKE_BINARY_DIR}/app.rc" "${CMAKE_BINARY_DIR}/app.res"
  DEPENDS "${CMAKE_BINARY_DIR}/app.rc" game/icon.ico ${MESHES} ${SURFACES} VERBATIM)

set_source_files_properties("${CMAKE_BINARY_DIR}/app.res" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)

file(GLOB PARTS CONFIGURE_DEPENDS game/*.cpp game/render/*.cpp game/world/*.cpp game/ui/*.cpp game/sound/*.cpp)
add_executable(game ${PARTS} "${CMAKE_BINARY_DIR}/version.cpp" "${CMAKE_BINARY_DIR}/app.res")
add_dependencies(game shaders)
set_target_properties(game PROPERTIES OUTPUT_NAME ProjectRide)
target_link_libraries(game PRIVATE rules physics d3d12 dxgi gdiplus gdi32 user32 shell32 ole32 avrt uuid)
target_link_options(game PRIVATE -s -mwindows -Wl,--subsystem,windows)

# Rides that were recorded, for tests/native.test.js.
add_executable(native_check native/check.cpp)
target_link_libraries(native_check PRIVATE physics)

# The same physics and rules for the tests that run in node.
add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/physics.wasm"
  COMMAND "${ZIG}" c++ -std=c++20 -O2 -Wall -Wextra -s -fno-exceptions -target wasm32-wasi -mexec-model=reactor
    -I. -Igame "$<TARGET_PROPERTY:physics,SOURCES>" "$<TARGET_PROPERTY:rules,SOURCES>" tests/bridge/wasm.cpp -o "${CMAKE_BINARY_DIR}/physics.wasm"
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
  DEPENDS $<TARGET_OBJECTS:physics> $<TARGET_OBJECTS:rules> tests/bridge/wasm.cpp VERBATIM COMMAND_EXPAND_LISTS)
add_custom_target(wasm ALL DEPENDS "${CMAKE_BINARY_DIR}/physics.wasm")

enable_testing()

# Every tests/cpp/<name>_test.cpp is a small program of its own.
file(GLOB CPP_TESTS CONFIGURE_DEPENDS tests/cpp/*_test.cpp)
file(GLOB OPTIONS CONFIGURE_DEPENDS game/ui/options.cpp game/ui/menu.cpp game/ui/key_names.cpp game/ui/xinput.cpp)
foreach(test ${CPP_TESTS})
  cmake_path(GET test STEM name)
  add_executable(${name} "${test}" ${OPTIONS})
  target_link_libraries(${name} PRIVATE rules physics)
  add_test(NAME ${name} COMMAND ${name})
endforeach()
target_sources(body_test PRIVATE game/world/rider.cpp)
target_sources(models_test PRIVATE game/render/models.cpp game/log.cpp)
target_compile_definitions(models_test PRIVATE MODELS="${CMAKE_SOURCE_DIR}/models/")
target_sources(sound_test PRIVATE game/sound/synth.cpp game/sound/recording.cpp)
file(GLOB SOUND CONFIGURE_DEPENDS game/sound/*.cpp)
target_sources(engine_test PRIVATE ${SOUND})
target_link_libraries(engine_test PRIVATE ole32 avrt uuid)

find_program(NODE node)
if(NOT NODE)
  # Only the tests need it, so the game still builds. But nobody may think that everything was tested.
  add_test(NAME node_is_missing COMMAND "${CMAKE_COMMAND}" -E echo "Install Node.js from nodejs.org: most tests need it.")
  set_tests_properties(node_is_missing PROPERTIES FAIL_REGULAR_EXPRESSION "Node.js")
  return()
endif()
file(GLOB TESTS CONFIGURE_DEPENDS tests/*.test.js)
foreach(test ${TESTS})
  cmake_path(GET test FILENAME name)
  string(REPLACE ".test.js" "" name "${name}")
  add_test(NAME ${name} COMMAND "${NODE}" --test "${test}")
endforeach()
