# VideoMuxer (视频封装工具)

基于 **C++**、**FFmpeg** 和 **V4L2** 实现的轻量级视频采集与封装工具。支持从本地摄像头实时采集指定分辨率的视频流，进行 H.264 编码，并封装为 MP4 或 TS 容器，支持按指定时间切片输出，适用于监控、录像、流媒体分段等场景。

### 功能特性

**实时采集**：通过 Linux V4L2 接口从摄像头设备采集原始视频帧，支持自定义分辨率与帧率。

**高效编码**：集成 FFmpeg (libx264) 进行实时 H.264 软件编码。

**灵活封装**：支持 MP4 和 TS（MPEG-TS）容器格式输出。

**分段切片**：支持按指定时间长度自动切片，便于后续上传、存储或 HLS 播放。

**配置灵活**：支持 YAML 配置文件，易于定制采集与编码参数。

### 技术架构

项目核心流程：

1. **V4L2 Capture**：打开摄像头设备，采集指定分辨率的原始帧。
2. **FFmpeg Encoder**：实时转换为合适格式并编码为 H.264 码流。
3. **FFmpeg Muxer**：将编码流封装为 MP4 或 TS 容器。
4. **分段输出**：根据用户指定时长自动切换输出文件，实现无缝切片。

### 依赖要求

编译前请确保系统已安装以下开发包：

- **FFmpeg** (>= 4.4，推荐 >= 5.x): `sudo apt install libavformat-dev libavcodec-dev libavutil-dev libswscale-dev libswresample-dev`
- **libv4l2**: `sudo apt install libv4l-dev`
- **yaml-cpp**: `sudo apt install libyaml-cpp-dev`
- **zlib**: `sudo apt install zlib1g-dev`
- **CMake** (>= 3.15): 构建工具
- 编译器：GCC/G++ (>= 9 推荐)

### 快速开始

1. 克隆项目

   ```shell
   git clone git@github.com:AlanRuir/Tool_VideoMuxer_Saturn.git
   cd VideoMuxer```

2. 编译项目

  ```shell
  Shellmkdir build && cd build
  cmake ..
  make -j$(nproc)
  ```

  运行程序

  ```shell
  ./VideoMuxer
  ```

  输出文件示例（切片模式）：2025_11_08_11_20_39.ts,  2025_11_08_11_20_50.ts, ...
  按 Ctrl+C 停止录制。

贡献与反馈
如果在使用过程中遇到问题或有改进建议，欢迎提交 Issue 或 Pull Request。
Author: zhangruiqiang ([githubalanraul@outlook.com](mailto:githubalanraul@outlook.com))
License: MIT