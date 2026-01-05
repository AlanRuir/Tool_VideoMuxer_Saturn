/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-24
@file      base_muxer.h
@brief     video muxer base class

************************************************************************************
*/

#ifndef __BASE_MUXER_H__
#define __BASE_MUXER_H__

#include <cstdint>
#include <cstddef>
#include <string>

class BaseMuxer
{
public:
    virtual ~BaseMuxer() = default;

    virtual bool Init(const std::string& output_file, int w, int h, int fps)               = 0;
    virtual void WriteFrame(const uint8_t* data, size_t size, int64_t pts_tb, bool is_key) = 0;
    virtual void Close()                                                                   = 0;

    virtual void SetSegmentDuration(int seconds)
    {
    }
    virtual void ForceSegment()
    {
    }
};

#endif // __BASE_MUXER_H__
