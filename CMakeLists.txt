cmake_minimum_required(VERSION 3.20)
project(VideoSwitch VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Qt 6.5 — local vendor install
set(QT_ROOT "${CMAKE_SOURCE_DIR}/vendor/qt/6.5.3/msvc2019_64" CACHE PATH "Qt install prefix")
set(CMAKE_PREFIX_PATH "${QT_ROOT}")

find_package(Qt6 REQUIRED COMPONENTS Widgets Test)

# FFmpeg 8.1 — local vendor install
set(FFMPEG_ROOT "${CMAKE_SOURCE_DIR}/vendor/ffmpeg/ffmpeg-8.1.1-full_build-shared" CACHE PATH "FFmpeg install prefix")
set(FFMPEG_INCLUDE_DIR "${FFMPEG_ROOT}/include")
set(FFMPEG_LIBRARY_DIR "${FFMPEG_ROOT}/lib")

enable_testing()

add_subdirectory(src)
add_subdirectory(tests)
