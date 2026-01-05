/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-25
@file      muxer_factory.h
@brief     muxer factory

************************************************************************************
*/

#ifndef __MUXER_FACTORY_H__
#define __MUXER_FACTORY_H__

#include "base_muxer.h"
#include <memory>
#include <string>

class MuxerFactory
{
public:
    static std::unique_ptr<BaseMuxer> Create(const std::string& format);
};

#endif // __MUXER_FACTORY_H__
