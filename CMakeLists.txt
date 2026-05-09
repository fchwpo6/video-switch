cmake_minimum_required(VERSION 3.20)
project(VideoSwitch VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# FFmpeg — adjust paths for your vcpkg install
set(FFMPEG_ROOT "$ENV{VCPKG_ROOT}/installed/x64-windows" CACHE PATH "FFmpeg install prefix")
set(FFMPEG_INCLUDE_DIR "${FFMPEG_ROOT}/include")
set(FFMPEG_LIBRARY_DIR "${FFMPEG_ROOT}/lib")

add_subdirectory(src)
add_subdirectory(tests)
