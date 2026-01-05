/** ********************************************************************************
Personal Project - Video Muxer

Copyright (C) 2025 zhangruiqiang. All rights reserved.

Licensed under the MIT License. See LICENSE file in the project root for details.

************************************************************************************
@author    zhangruiqiang <githubalanraul@outlook.com>
@date      2025-11-25
@file      main.cpp
@brief     main

************************************************************************************
*/

#include "config.h"
#include "muxer_factory.h"
#include "camera_capture.h"
#include <iostream>

int main()
{
    auto config = Config::Load("../config.yaml");
    auto muxer  = MuxerFactory::Create(config.format);
    if (!muxer)
    {
        std::cerr << "Unsupported format: " << config.format << std::endl;
        return -1;
    }

    if (config.segment_duration)
    {
        muxer->SetSegmentDuration(config.segment_duration);
    }

    auto camera = std::make_unique<CameraCapture>(config.width, config.height, config.fps);

    if (!muxer->Init(config.output_file, config.width, config.height, config.fps))
    {
        std::cerr << "Muxer init failed\n";
        return -1;
    }

    camera->SetOutput(muxer.get());
    if (!camera->Start())
    {
        std::cerr << "Camera start failed\n";
        return -1;
    }

    std::cout << "Streaming to " << config.output_file << " ... Press Enter to stop.\n";
    std::cin.get();

    camera->Stop();
    muxer->Close();

    std::cout << "Done.\n";
    return 0;
}
