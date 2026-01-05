/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-24
@file      camera_capture.h
@brief     camera capture

************************************************************************************
*/

#ifndef __CAMERA_CAPTURE_H__
#define __CAMERA_CAPTURE_H__

#include "base_muxer.h"
#include <atomic>
#include <thread>
#include <memory>

class CameraCapture
{
public:
    CameraCapture(int width, int height, int fps);
    ~CameraCapture();

    bool Start();
    void Stop();
    void SetOutput(BaseMuxer* muxer);

private:
    void EncodeLoop();

    int               width_, height_, fps_;
    BaseMuxer*        output_ = nullptr;
    std::atomic<bool> running_{false};
    std::thread       thread_;
};

#endif // __CAMERA_CAPTURE_H__
