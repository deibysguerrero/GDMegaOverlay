cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
set(CMAKE_OSX_ARCHITECTURES "x86_64")
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

set(SKIP_BUILDING_CODEGEN off)

# Permite dependencias antiguas (nlohmann-json, etc.) con CMake 4
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

project(GDMegaOverlay LANGUAGES CXX VERSION 1.0.0)

# Android usa su propio código (src/android), basado solo en hooks de Geode
if (ANDROID)
  add_library(${PROJECT_NAME} SHARED
    src/android/Features.cpp
    src/android/Hooks.cpp
    src/android/Menu.cpp
    src/android/Recorder.cpp
  )
  add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

  set(IMGUI_VERSION "v1.92.4" CACHE STRING "" FORCE)
  set(IMGUI_HOOK_EARLY OFF CACHE BOOL "" FORCE)
  CPMAddPackage("gh:matcool/gd-imgui-cocos#934958c68b1f050a8976d893584fa71368c1df1f")
  target_link_libraries(${PROJECT_NAME} imgui-cocos)

  # FFmpeg API solo se usa por eventos: no hace falta descargarlo para compilar
  setup_geode_mod(${PROJECT_NAME} EXTERNALS eclipse.ffmpeg-api:2.0.0)
  return()
endif()

file(GLOB SOURCES
  src/*.cpp
  src/*.h
  src/*.c
  src/GUI/*.cpp
  src/GUI/*.h
  src/Hacks/*.cpp
  src/JsonPatches/*.cpp
  src/Macrobot/*.cpp
  src/DiscordRPCManager/*.cpp
)

# Set up the mod binary
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
  message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
  message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

target_include_directories(${PROJECT_NAME} PRIVATE src/)

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

set(IMGUI_VERSION "v1.89.2")
CPMAddPackage("gh:maxnut/gd-imgui-cocos#6c8e0d1")

target_link_libraries(${PROJECT_NAME} imgui-cocos)

# Set up dependencies, resources, link Geode
setup_geode_mod(${PROJECT_NAME})


# Get needed modules
include(cmake/git.cmake)

message("Getting modules\n")
include(cmake/nhjson.cmake)
set(BUILD_PROGRAMS OFF)
set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)
set(BUILD_EXAMPLES OFF)

target_include_directories(${PROJECT_NAME} PRIVATE
  ${nhjson_SOURCE_DIR}/single_include
)

# === Desktop-only dependencies ===
# discord-rpc, portable-file-dialogs and subprocess only support
# Windows/macOS/Linux desktop builds: discord-rpc needs a local Discord IPC
# socket, portable-file-dialogs needs a native OS file picker (GTK/Win32/Cocoa),
# and subprocess is used here to spawn ffmpeg.exe. None of that exists on
# Android, so these are skipped entirely for Android builds. Source files
# that use them are guarded behind `#ifndef GEODE_IS_ANDROID` (see
# DiscordRPCManager, Macrobot/Record.cpp, Macrobot/Clickpacks.cpp).
if (NOT ANDROID)
  include(cmake/discord-rpc.cmake)
  include(cmake/portable-file-dialogs.cmake)
  include(cmake/subprocess.cmake)

  target_include_directories(${PROJECT_NAME} PRIVATE
    ${discord-rpc_SOURCE_DIR}/include
    ${portable-file-dialogs_SOURCE_DIR}
    ${subprocess_SOURCE_DIR}/include
  )

  target_link_libraries(${PROJECT_NAME} discord-rpc)
else()
  message(STATUS "Android build: skipping discord-rpc / portable-file-dialogs / subprocess (desktop-only)")
endif()

include(cmake/gdr.cmake)

target_include_directories(${PROJECT_NAME} PRIVATE
  ${gdr_SOURCE_DIR}/include/gdr
)
