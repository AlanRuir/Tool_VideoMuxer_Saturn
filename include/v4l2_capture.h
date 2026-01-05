/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-25
@file      v4l2_capture.h
@brief     v4l2 capture

************************************************************************************
*/

#ifndef __V4L2_CAPTURE_H__
#define __V4L2_CAPTURE_H__

#include <string>
#include <vector>
#include <functional>
#include <thread>
#include <atomic>

extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
#include <libavutil/time.h>
}

#include <linux/videodev2.h>

struct MmapBuffer
{
    void*  start  = nullptr;
    size_t length = 0;
};

class V4L2Capture
{
public:
    using FrameCallback = std::function<void(const uint8_t* data, size_t size, int64_t pts)>;

    V4L2Capture(int width = 640, int height = 480, int fps = 30);
    ~V4L2Capture();

    bool open(const std::string& device = "/dev/video0");
    void close();

    bool startEncoding(FrameCallback callback);
    void stopEncoding();

private:
    bool initV4L2();
    bool initFFmpeg();
    bool grabFrame();
    void cleanup();

    int fd_ = -1;
    int width_, height_, fps_;

    std::array<MmapBuffer, 4>         mmap_buffers_;
    std::vector<std::vector<uint8_t>> buffers_{4};
    struct v4l2_buffer                v4l2_buf_;

    AVCodecContext* codec_ctx_ = nullptr;
    AVFrame*        frame_     = nullptr;
    AVPacket*       pkt_       = nullptr;
    SwsContext*     sws_ctx_   = nullptr;

    FrameCallback     callback_;
    std::atomic<bool> encoding_{false};
    std::thread       thread_;
};

#endif // __V4L2_CAPTURE_H__
