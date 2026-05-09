cmake_minimum_required(VERSION 3.20)
project(VideoSwitch VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# FFmpeg — adjust paths for your vcpkg install
set(FFMPEG_ROOT "$ENV{VCPKG_ROOT}/installed/x64-windows" CACHE PATH "FFmpeg install prefix")
if(NOT EXISTS "${FFMPEG_ROOT}")
    message(WARNING "FFMPEG_ROOT not found (${FFMPEG_ROOT}), set it manually if FFmpeg is installed elsewhere")
endif()
set(FFMPEG_INCLUDE_DIR "${FFMPEG_ROOT}/include")
set(FFMPEG_LIBRARY_DIR "${FFMPEG_ROOT}/lib")

enable_testing()

add_subdirectory(src)
add_subdirectory(tests)
