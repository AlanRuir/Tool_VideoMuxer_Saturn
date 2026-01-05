/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-25
@file      muxer_factory.cpp
@brief     muxer factory

************************************************************************************
*/

#include "muxer_factory.h"
#include "fmp4_muxer.h"
#include "ts_muxer.h"

std::unique_ptr<BaseMuxer> MuxerFactory::Create(const std::string& format)
{
    if (format == "mp4")
        return std::make_unique<Fmp4Muxer>();
    if (format == "ts")
        return std::make_unique<TsMuxer>();
    return nullptr;
}
