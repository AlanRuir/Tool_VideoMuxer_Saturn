/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-25
@file      ts_muxer.cpp
@brief     TS muxer

************************************************************************************
*/

#include "ts_muxer.h"
#include <iostream>

TsMuxer::TsMuxer() = default;

TsMuxer::~TsMuxer()
{
    Close();
}

/* --------------------------------------------------------------------- */
/*  Init：只打开第一个段，记录宽高，忽略传入的文件名（统一使用时间戳） */
bool TsMuxer::Init(const std::string& /*output_file*/,
                   int w, int h, int /*fps*/)
{
    width_  = w;
    height_ = h;

    segment_start_pts_us_ = 0;
    need_new_segment_     = false;

    return OpenNewSegment(); // 打开第 1 个段
}

/* --------------------------------------------------------------------- */
/*  生成 YYYY_MM_DD_hh_mm_ss.ts 并打开新段 */
bool TsMuxer::OpenNewSegment()
{
    CloseCurrentSegment();

    // ---- 时间戳文件名（当前目录）----
    auto now   = std::chrono::system_clock::now();
    auto timet = std::chrono::system_clock::to_time_t(now);

    std::ostringstream oss;
    oss << "./"
        << std::put_time(std::localtime(&timet), "%Y_%m_%d_%H_%M_%S")
        << ".ts";
    std::string filename = oss.str();

    if (avformat_alloc_output_context2(&fmt_ctx_, nullptr, "mpegts", filename.c_str()) < 0)
    {
        std::cerr << "Failed to create TS output context for: " << filename << "\n";
        return false;
    }

    const AVCodec* codec = avcodec_find_encoder_by_name("libx264");
    if (!codec)
    {
        std::cerr << "TS H.264 codec not found\n";
        return false;
    }

    stream_ = avformat_new_stream(fmt_ctx_, codec);
    if (!stream_)
    {
        std::cerr << "Failed to create TS stream\n";
        return false;
    }

    // time_base = 1/1000  → 毫秒，方便 pts 换算
    stream_->time_base = {1, 1000};

    auto* par       = stream_->codecpar;
    par->codec_id   = AV_CODEC_ID_H264;
    par->codec_type = AVMEDIA_TYPE_VIDEO;
    par->width      = width_;
    par->height     = height_;
    par->format     = AV_PIX_FMT_YUV420P;

    if (!(fmt_ctx_->oformat->flags & AVFMT_NOFILE))
    {
        if (avio_open(&fmt_ctx_->pb, filename.c_str(), AVIO_FLAG_WRITE) < 0)
        {
            std::cerr << "Failed to open TS file: " << filename << "\n";
            return false;
        }
    }

    if (avformat_write_header(fmt_ctx_, nullptr) < 0)
    {
        std::cerr << "Failed to write TS header\n";
        return false;
    }

    opened_               = true;
    segment_start_pts_us_ = 0;
    std::cout << "New TS segment: " << filename << std::endl;
    return true;
}

/* --------------------------------------------------------------------- */
void TsMuxer::WriteFrame(const uint8_t* data, size_t size,
                         int64_t pts_us, bool is_key)
{
    if (!opened_ || size == 0)
        return;

    if (segment_start_pts_us_ == 0)
        segment_start_pts_us_ = pts_us;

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
        std::cerr << "Error writing TS frame\n";
    // av_interleaved_write_frame 内部已 unref pkt
}

/* --------------------------------------------------------------------- */
void TsMuxer::CloseCurrentSegment()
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

void TsMuxer::Close()
{
    CloseCurrentSegment();
}
