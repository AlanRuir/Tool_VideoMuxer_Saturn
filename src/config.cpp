/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-26
@file      config.cpp
@brief     program config

************************************************************************************
*/

#include "config.h"
#include <yaml-cpp/yaml.h>
#include <iostream>

Config Config::Load(const std::string& path)
{
    Config cfg;
    try
    {
        auto node            = YAML::LoadFile(path);
        cfg.width            = node["width"].as<int>(cfg.width);
        cfg.height           = node["height"].as<int>(cfg.height);
        cfg.fps              = node["fps"].as<int>(cfg.fps);
        cfg.format           = node["video_format"].as<std::string>(cfg.format);
        cfg.output_file      = node["output_file"].as<std::string>(cfg.output_file);
        cfg.segment_duration = node["segment_duration"].as<int>(cfg.segment_duration);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Config load failed: " << e.what() << "\nUsing defaults.\n";
    }
    return cfg;
}
