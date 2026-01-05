/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-26
@file      config.h
@brief     program config

************************************************************************************
*/

#ifndef __CONFIG_H__
#define __CONFIG_H__

#include <string>

struct Config
{
    int         width            = 640;
    int         height           = 480;
    int         fps              = 30;
    std::string format           = "mp4";
    std::string output_file      = "output.mp4";
    int         segment_duration = 60;

    static Config Load(const std::string& path);
};

#endif // __CONFIG_H__
