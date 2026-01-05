/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-25
@file      v4l2_capture.cpp
@brief     v4l2 capture

************************************************************************************
*/

#include "v4l2_capture.h"
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <cstring>
#include <chrono>
#include <thread>
#include <atomic>

extern "C"
{
#include <libavutil/opt.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
#include <libavutil/time.h>
}

V4L2Capture::V4L2Capture(int width, int height, int fps)
    : fd_(-1)
    , width_(width)
    , height_(height)
    , fps_(fps)
{
}

V4L2Capture::~V4L2Capture()
{
    stopEncoding();
    close();
}

bool V4L2Capture::open(const std::string& device)
{
    fd_ = ::open(device.c_str(), O_RDWR);
    if (fd_ < 0)
    {
        std::cerr << "Cannot open device: " << device << std::endl;
        return false;
    }

    if (!initV4L2() || !initFFmpeg())
    {
        ::close(fd_);
        fd_ = -1;
        return false;
    }

    return true;
}

void V4L2Capture::close()
{
    stopEncoding();
    cleanup();
    if (fd_ >= 0)
    {
        ::close(fd_);
        fd_ = -1;
    }
}

bool V4L2Capture::initV4L2()
{
    struct v4l2_capability cap;
    if (ioctl(fd_, VIDIOC_QUERYCAP, &cap) < 0)
    {
        std::cerr << "VIDIOC_QUERYCAP failed\n";
        return false;
    }

    struct v4l2_format fmt  = {};
    fmt.type                = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width       = width_;
    fmt.fmt.pix.height      = height_;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field       = V4L2_FIELD_ANY;
    if (ioctl(fd_, VIDIOC_S_FMT, &fmt) < 0)
    {
        std::cerr << "VIDIOC_S_FMT failed\n";
        return false;
    }

    struct v4l2_requestbuffers req = {};
    req.count                      = 4;
    req.type                       = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory                     = V4L2_MEMORY_MMAP;
    if (ioctl(fd_, VIDIOC_REQBUFS, &req) < 0)
    {
        std::cerr << "VIDIOC_REQBUFS failed\n";
        return false;
    }

    for (int i = 0; i < 4; ++i)
    {
        struct v4l2_buffer buf = {};
        buf.type               = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory             = V4L2_MEMORY_MMAP;
        buf.index              = i;
        if (ioctl(fd_, VIDIOC_QUERYBUF, &buf) < 0)
            return false;

        void* start = mmap(nullptr, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, buf.m.offset);
        if (start == MAP_FAILED)
            return false;

        // 关键：只记录指针，不拷贝！
        mmap_buffers_[i].start  = start;
        mmap_buffers_[i].length = buf.length;

        if (ioctl(fd_, VIDIOC_QBUF, &buf) < 0)
            return false;
    }

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (ioctl(fd_, VIDIOC_STREAMON, &type) < 0)
    {
        std::cerr << "VIDIOC_STREAMON failed\n";
        return false;
    }

    return true;
}

bool V4L2Capture::initFFmpeg()
{
    const AVCodec* codec = avcodec_find_encoder_by_name("libx264");
    if (!codec)
    {
        std::cerr << "V4L2Capture: H.264 codec not found\n";
        return false;
    }

    codec_ctx_ = avcodec_alloc_context3(codec);
    if (!codec_ctx_)
        return false;

    codec_ctx_->width        = width_;
    codec_ctx_->height       = height_;
    codec_ctx_->time_base    = {1, fps_};
    codec_ctx_->framerate    = {fps_, 1};
    codec_ctx_->pix_fmt      = AV_PIX_FMT_YUV420P;
    codec_ctx_->gop_size     = 25;
    codec_ctx_->max_b_frames = 0;
    codec_ctx_->bit_rate     = 2000000;

    AVDictionary* opts = nullptr;
    av_dict_set(&opts, "preset", "ultrafast", 0);
    av_dict_set(&opts, "tune", "zerolatency", 0);

    if (avcodec_open2(codec_ctx_, codec, &opts) < 0)
    {
        std::cerr << "avcodec_open2 failed\n";
        av_dict_free(&opts);
        return false;
    }
    av_dict_free(&opts);

    frame_ = av_frame_alloc();
    pkt_   = av_packet_alloc();
    if (!frame_ || !pkt_)
        return false;

    frame_->format = AV_PIX_FMT_YUV420P;
    frame_->width  = width_;
    frame_->height = height_;
    if (av_frame_get_buffer(frame_, 0) < 0)
        return false;

    sws_ctx_ = sws_getContext(
        width_, height_, AV_PIX_FMT_YUYV422,
        width_, height_, AV_PIX_FMT_YUV420P,
        SWS_BILINEAR, nullptr, nullptr, nullptr);

    return sws_ctx_ != nullptr;
}

bool V4L2Capture::startEncoding(FrameCallback callback)
{
    if (encoding_ || fd_ < 0)
    {
        return false;
    }
    callback_ = callback;
    encoding_ = true;

    thread_ = std::thread([this]() {
        int64_t base_pts = 0;
        bool first_frame = true;

        while (encoding_) {
            if (!grabFrame()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                continue;
            }

            uint8_t* yuyv_data = buffers_[v4l2_buf_.index].data();
            uint8_t* src_data[4] = { yuyv_data, nullptr, nullptr, nullptr };
            int src_linesize[4] = { width_ * 2, 0, 0, 0 };

            sws_scale(sws_ctx_, src_data, src_linesize, 0, height_,
                      frame_->data, frame_->linesize);

            if (first_frame) {
                base_pts = av_gettime_relative();
                first_frame = false;
            }
            frame_->pts = av_rescale_q(av_gettime_relative() - base_pts, {1, 1000000}, codec_ctx_->time_base);

            if (avcodec_send_frame(codec_ctx_, frame_) < 0) continue;

            while (true) {
                int ret = avcodec_receive_packet(codec_ctx_, pkt_);
                if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) break;
                if (ret < 0) break;

                int64_t pts_us = frame_->pts * 1000000LL / fps_; 
                if (callback_) {
                    callback_(pkt_->data, pkt_->size, pts_us);
                }
                av_packet_unref(pkt_);
            }
        } });

    return true;
}

void V4L2Capture::stopEncoding()
{
    encoding_ = false;
    if (thread_.joinable())
        thread_.join();
}

bool V4L2Capture::grabFrame()
{
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(fd_, &fds);
    struct timeval tv = {0, 10000};
    if (select(fd_ + 1, &fds, nullptr, nullptr, &tv) <= 0)
        return false;

    struct v4l2_buffer buf = {};
    buf.type               = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory             = V4L2_MEMORY_MMAP;
    if (ioctl(fd_, VIDIOC_DQBUF, &buf) < 0)
        return false;

    int idx = buf.index;
    buffers_[idx].resize(buf.bytesused);
    std::memcpy(buffers_[idx].data(), mmap_buffers_[idx].start, buf.bytesused);

    v4l2_buf_ = buf;

    if (ioctl(fd_, VIDIOC_QBUF, &buf) < 0)
        return false;
    return true;
}

void V4L2Capture::cleanup()
{
    if (sws_ctx_)
        sws_freeContext(sws_ctx_);
    if (frame_)
        av_frame_free(&frame_);
    if (pkt_)
        av_packet_free(&pkt_);
    if (codec_ctx_)
        avcodec_free_context(&codec_ctx_);
}
