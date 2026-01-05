/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-24
@file      camera_capture.cpp
@brief     camera capture

************************************************************************************
*/

#include "camera_capture.h"
#include "v4l2_capture.h"
#include <chrono>
#include <memory>

CameraCapture::CameraCapture(int w, int h, int f)
    : width_(w)
    , height_(h)
    , fps_(f)
{
}

CameraCapture::~CameraCapture()
{
    Stop();
}

void CameraCapture::SetOutput(BaseMuxer* muxer)
{
    output_ = muxer;
}

bool CameraCapture::Start()
{
    if (running_)
        return false;

    auto v4l2 = std::make_unique<V4L2Capture>(width_, height_, fps_);
    if (!v4l2->open("/dev/video0"))
    {
        return false;
    }

    running_ = true;
    thread_  = std::thread([this, v4l2 = std::move(v4l2)]() mutable {
        int64_t first_pts = -1;

        v4l2->startEncoding([this, &first_pts](const uint8_t* data, size_t size, int64_t pts_us) {
            if (!running_) 
            {
                return;
            }

            if (first_pts == -1) first_pts = pts_us;
            int64_t pts_rel = pts_us - first_pts;

            bool is_key = (size > 4) && ((data[4] & 0x1F) == 5);
            if (output_)
            {
                output_->WriteFrame(data, size, pts_rel, is_key);
            }
        });

        while (running_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        v4l2->stopEncoding(); });

    return true;
}

void CameraCapture::Stop()
{
    running_ = false;
    if (thread_.joinable())
    {
        thread_.join();
    }
}
