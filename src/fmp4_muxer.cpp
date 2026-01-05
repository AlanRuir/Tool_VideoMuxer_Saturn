/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-25
@file      fmp4_muxer.cpp
@brief     MP4 muxer

************************************************************************************
*/

#include "fmp4_muxer.h"
#include <iostream>
#include <iomanip>
#include <sstream>

Fmp4Muxer::Fmp4Muxer()
    : fmt_ctx_(nullptr)
    , stream_(nullptr)
    , opened_(false)
    , segment_duration_(60)
    , need_new_segment_(false)
{
}

Fmp4Muxer::~Fmp4Muxer()
{
    Close();
}

bool Fmp4Muxer::Init(const std::string& filename, int width, int height, int fps)
{
    width_  = width;
    height_ = height;

    segment_start_pts_us_ = 0;
    need_new_segment_     = false;

    return OpenNewSegment();
}

void Fmp4Muxer::WriteFrame(const uint8_t* data, size_t size, int64_t pts_us, bool is_key)
{
    if (!opened_ || size == 0)
    {
        return;
    }

    if (segment_start_pts_us_ == 0)
    {
        segment_start_pts_us_ = pts_us;
    }

    int64_t elapsed_ms = (pts_us - segment_start_pts_us_) / 1000;

    if (need_new_segment_ || elapsed_ms >= static_cast<int64_t>(segment_duration_) * 1000)
    {
        if (!OpenNewSegment())
        {
            return;
        }
        segment_start_pts_us_ = pts_us;
        need_new_segment_     = false;
        elapsed_ms            = 0;
    }

    AVPacket pkt{};
    av_init_packet(&pkt);
    pkt.data         = const_cast<uint8_t*>(data);
    pkt.size         = static_cast<int>(size);
    pkt.stream_index = 0;

    // pts / dts → stream time_base（毫秒）
    int64_t pts_rel_us = pts_us - segment_start_pts_us_;
    pkt.pts = pkt.dts = av_rescale_q(pts_rel_us, {1, 1000000}, stream_->time_base);

    if (is_key)
        pkt.flags |= AV_PKT_FLAG_KEY;

    int ret = av_interleaved_write_frame(fmt_ctx_, &pkt);
    if (ret < 0)
        std::cerr << "Error writing MP4 frame\n";
    // av_interleaved_write_frame 内部已 unref pkt
}

void Fmp4Muxer::Close()
{
    CloseCurrentSegment();
}

void Fmp4Muxer::SetSegmentDuration(int seconds)
{
    segment_duration_ = seconds;
}

void Fmp4Muxer::ForceSegment()
{
    need_new_segment_ = true;
}

bool Fmp4Muxer::OpenNewSegment()
{
    CloseCurrentSegment();

    auto now   = std::chrono::system_clock::now();
    auto timet = std::chrono::system_clock::to_time_t(now);

    std::ostringstream oss;
    oss << "./"
        << std::put_time(std::localtime(&timet), "%Y_%m_%d_%H_%M_%S")
        << ".mp4";
    std::string filename = oss.str();

    if (avformat_alloc_output_context2(&fmt_ctx_, nullptr, "mp4", filename.c_str()) < 0)
    {
        return false;
    }

    fmt_ctx_->oformat->flags |= AVFMT_GLOBALHEADER;
    av_dict_set(&fmt_ctx_->metadata, "movflags", "frag_keyframe_empty_moov+separate_moof+omit_tfhd_offset", 0);

    const AVCodec* codec = avcodec_find_encoder_by_name("libx264");
    stream_              = avformat_new_stream(fmt_ctx_, codec);
    if (!stream_)
        return false;

    stream_->time_base            = {1, 1000};
    stream_->codecpar->codec_id   = AV_CODEC_ID_H264;
    stream_->codecpar->codec_type = AVMEDIA_TYPE_VIDEO;
    stream_->codecpar->width      = width_;
    stream_->codecpar->height     = height_;
    stream_->codecpar->format     = AV_PIX_FMT_YUV420P;

    if (!(fmt_ctx_->oformat->flags & AVFMT_NOFILE))
    {
        if (avio_open(&fmt_ctx_->pb, filename.c_str(), AVIO_FLAG_WRITE) < 0)
        {
            return false;
        }
    }

    if (avformat_write_header(fmt_ctx_, nullptr) < 0)
    {
        return false;
    }

    opened_               = true;
    segment_start_pts_us_ = 0;
    std::cout << "New MP4 segment: " << filename << std::endl;
    return true;
}

void Fmp4Muxer::CloseCurrentSegment()
{
    if (!opened_ || !fmt_ctx_)
        return;

    av_write_trailer(fmt_ctx_);

    if (!(fmt_ctx_->oformat->flags & AVFMT_NOFILE))
        avio_closep(&fmt_ctx_->pb);

    avformat_free_context(fmt_ctx_);
    fmt_ctx_ = nullptr;
    stream_  = nullptr;
    opened_  = false;
}
