enable_testing()

set(CMAKE_AUTOMOC ON)

add_executable(test_ffmpeg_wrapper
    test_ffmpeg_wrapper.cpp
    ../src/ffmpeg/FFmpegConversion.cpp
    ../src/ffmpeg/Demuxer.cpp
    ../src/ffmpeg/Decoder.cpp
    ../src/ffmpeg/Encoder.cpp
    ../src/ffmpeg/FilterGraph.cpp
)

target_include_directories(test_ffmpeg_wrapper PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${FFMPEG_INCLUDE_DIR}
)
target_link_directories(test_ffmpeg_wrapper PRIVATE ${FFMPEG_LIBRARY_DIR})
target_link_libraries(test_ffmpeg_wrapper PRIVATE
    Qt6::Core
    Qt6::Test
    avformat avcodec avutil swscale swresample
)

add_test(NAME ffmpeg_wrapper COMMAND test_ffmpeg_wrapper)
