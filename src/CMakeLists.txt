# TODO: Uncomment as source files are created in subsequent tasks.
set(SOURCES
    main.cpp
#    ui/MainWindow.cpp
#    ui/FileListPanel.cpp
#    ui/OutputConfigPanel.cpp
#    ui/EncodeParamsPanel.cpp
#    ui/ProgressPanel.cpp
#    ui/TaskItemDelegate.cpp
#    core/ConversionTask.cpp
#    core/QueueManager.cpp
#    core/ConversionWorker.cpp
#    ffmpeg/FFmpegConversion.cpp
#    ffmpeg/Demuxer.cpp
#    ffmpeg/Decoder.cpp
#    ffmpeg/Encoder.cpp
#    ffmpeg/FilterGraph.cpp
)

set(HEADERS
#    ui/MainWindow.h
#    ui/FileListPanel.h
#    ui/OutputConfigPanel.h
#    ui/EncodeParamsPanel.h
#    ui/ProgressPanel.h
#    ui/TaskItemDelegate.h
#    core/ConversionTask.h
#    core/QueueManager.h
#    core/ConversionWorker.h
#    core/OutputConfig.h
#    ffmpeg/FFmpegTypes.h
#    ffmpeg/FFmpegConversion.h
#    ffmpeg/Demuxer.h
#    ffmpeg/Decoder.h
#    ffmpeg/Encoder.h
#    ffmpeg/FilterGraph.h
)

qt_add_executable(VideoSwitch WIN32 ${SOURCES} ${HEADERS})

target_include_directories(VideoSwitch PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(VideoSwitch PRIVATE ${FFMPEG_INCLUDE_DIR})
target_link_directories(VideoSwitch PRIVATE ${FFMPEG_LIBRARY_DIR})
target_link_libraries(VideoSwitch PRIVATE
    Qt6::Widgets
    avformat avcodec avutil swscale swresample
)

# Windows resources
if(WIN32)
    target_sources(VideoSwitch PRIVATE ${CMAKE_SOURCE_DIR}/resources/app.rc)
endif()
