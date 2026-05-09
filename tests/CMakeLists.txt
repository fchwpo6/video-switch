enable_testing()

add_executable(test_ffmpeg_wrapper
    test_ffmpeg_wrapper.cpp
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
