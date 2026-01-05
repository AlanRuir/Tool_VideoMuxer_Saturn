/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-25
@file      fmp4_muxer.h
@brief     MP4 muxer

************************************************************************************
*/

#ifndef __FMP4_MUXER_H__
#define __FMP4_MUXER_H__

#include "base_muxer.h"
extern "C"
{
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
}
#include <string>
#include <chrono>
#include <iomanip>
#include <sstream>

class Fmp4Muxer : public BaseMuxer
{
public:
    Fmp4Muxer();
    ~Fmp4Muxer() override;

    bool Init(const std::string& output_file, int w, int h, int fps) override;
    void WriteFrame(const uint8_t* data, size_t size, int64_t pts_us, bool is_key) override;
    void Close() override;

    void SetSegmentDuration(int seconds) override;
    void ForceSegment() override;

private:
    bool OpenNewSegment();
    void CloseCurrentSegment();

private:
    AVFormatContext* fmt_ctx_ = nullptr;
    AVStream*        stream_  = nullptr;
    bool             opened_  = false;

    int     segment_duration_     = 300;
    int64_t segment_start_pts_us_ = 0;
    bool    need_new_segment_     = false;

    int width_  = 0;
    int height_ = 0;
};

#endif // __FMP4_MUXER_H__
