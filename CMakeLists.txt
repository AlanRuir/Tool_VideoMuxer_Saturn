cmake_minimum_required(VERSION 3.10)
project(VideoMuxer LANGUAGES C CXX)

# ----------------------------------------------------------------------
# 编译选项
# ----------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 基础警告 + 64 位
add_compile_options(
    -m64 -Wall -Wextra
)

# ----------------------------------------------------------------------
# 第三方库
# ----------------------------------------------------------------------
find_package(PkgConfig REQUIRED)

# ---- FFmpeg -----------------------------------------------------------
pkg_check_modules(FFMPEG REQUIRED
    libavformat
    libavcodec
    libavutil
    libswscale
    libswresample
)

# ---- yaml-cpp ---------------------------------------------------------
find_package(yaml-cpp REQUIRED)

# ---- zlib -------------------------------------------------------------
find_package(ZLIB REQUIRED)

# ---- libv4l2 (V4L2 捕获) ---------------------------------------------
pkg_check_modules(LIBV4L2 REQUIRED libv4l2)

# ----------------------------------------------------------------------
# 可执行文件
# ----------------------------------------------------------------------
add_executable(VideoMuxer
    src/main.cpp
    src/fmp4_muxer.cpp
    src/ts_muxer.cpp
    src/v4l2_capture.cpp
    src/camera_capture.cpp
    src/config.cpp
    src/muxer_factory.cpp
)

# ----------------------------------------------------------------------
# 包含目录
# ----------------------------------------------------------------------
target_include_directories(VideoMuxer PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${FFMPEG_INCLUDE_DIRS}
    ${LIBV4L2_INCLUDE_DIRS}
    ${ZLIB_INCLUDE_DIRS}
)

# ----------------------------------------------------------------------
# 链接库
# ----------------------------------------------------------------------
target_link_libraries(VideoMuxer PRIVATE
    # FFmpeg
    ${FFMPEG_LIBRARIES}
    avformat
    avcodec
    avutil
    swscale
    swresample

    # yaml-cpp
    yaml-cpp

    # zlib
    ${ZLIB_LIBRARIES}

    # libv4l2
    ${LIBV4L2_LIBRARIES}

    # 系统库
    m
    pthread
    dl
)

# ----------------------------------------------------------------------
# 链接选项（FFmpeg 可能带有额外的 -L/-l）
# ----------------------------------------------------------------------
target_link_options(VideoMuxer PRIVATE ${FFMPEG_LDFLAGS})
