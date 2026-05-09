# Video Switch — 视频格式转换工具设计文档

> 版本: v1.0 | 日期: 2026-05-09 | 状态: 设计中

---

## 一、项目概述

Video Switch 是一款基于 Qt + FFmpeg 的视频格式转换桌面工具，支持常见视频格式之间的互转。兼顾普通用户的简洁操作和技术用户的高级参数调节需求，并提供批量转换与队列管理能力。

- **目标用户**: 普通用户（一键转换）+ 技术用户（参数可调）
- **开发语言**: C/C++
- **UI 框架**: Qt 6.x (Widgets)
- **编解码核心**: FFmpeg (libavformat / libavcodec / libswscale)
- **目标平台**: Windows 优先（后续可扩展 macOS/Linux）

---

## 二、架构设计

### 2.1 技术选型

采用**方案二：FFmpeg 库直连**（非 CLI 封装、非多进程）。理由：帧级进度精确、干净取消支持、不依赖外部可执行文件。

### 2.2 整体分层

```
┌─────────────────────────────────────────────┐
│                  UI 层 (Qt Widgets)           │
│  ┌─────────┐ ┌──────────┐ ┌──────────────┐  │
│  │ 主窗口   │ │ 批量队列  │ │  高级参数面板  │  │
│  │ MainWin  │ │ TaskList  │ │  EncoderPanel │  │
│  └─────────┘ └──────────┘ └──────────────┘  │
├─────────────────────────────────────────────┤
│               业务逻辑层 (C++)               │
│  ┌──────────────┐ ┌──────────────────────┐  │
│  │ ConversionJob│ │ QueueManager         │  │
│  │ (单个任务)     │ │ (队列调度/暂停/取消)  │  │
│  └──────────────┘ └──────────────────────┘  │
├─────────────────────────────────────────────┤
│             FFmpeg 封装层 (C API)            │
│  ┌──────────┐ ┌──────────┐ ┌─────────────┐ │
│  │ Demuxer  │ │ Decoder  │ │  Encoder    │ │
│  │ (解封装)  │ │ (解码)    │ │  (编码+封装) │ │
│  └──────────┘ └──────────┘ └─────────────┘ │
├─────────────────────────────────────────────┤
│              FFmpeg Libraries                │
│  libavformat  libavcodec  libswscale  ...   │
└─────────────────────────────────────────────┘
```

**依赖原则（单向）**:

```
ui/ ──> core/ ──> ffmpeg/(C API) ──> libav*
```

- UI 层不直接依赖 FFmpeg，只与 `ConversionTask` / `QueueManager` 交互
- FFmpeg 封装层提供纯 C 接口，不依赖 Qt
- `core/` 层是粘合剂：通过 Qt 信号/槽连接 UI 与底层

### 2.3 线程模型

```
UI 主线程                    Worker QThread
    │                             │
    │  start() ──────────────────>│
    │                             │ 读取输入文件头
    │                             │ 打开解码器
    │                             │ 打开编码器
    │                             │
    │  progressChanged(15%) <─────│
    │  更新进度条                  │
    │  progressChanged(50%) <─────│
    │  更新进度条                  │
    │                             │
    │  暂停 ─────────────────────>│
    │                             │ (循环中检查标志,睡眠等待)
    │  恢复 ─────────────────────>│
    │                             │
    │  progressChanged(100%) <────│
    │  taskFinished() <───────────│
    │                             │
    │  开始下一个任务 ────────────>│
```

- Worker 线程执行 FFmpeg 密集操作，UI 线程仅处理界面更新
- `shouldStop` 用 `std::atomic<bool>`，Worker 循环中每帧检查，确保干净退出
- 暂停通过 `QMutex + QWaitCondition` 实现

### 2.4 线程安全设计

| 保护对象 | 机制 | 说明 |
|---------|------|------|
| QueueManager 内部状态 | `QReadWriteLock` | 多读单写；UI 读取队列状态获取读锁，添加/移除任务获取写锁 |
| Worker 停止标志 | `std::atomic<bool>` | 无锁，Worker 循环中轮询检查 |
| Worker 暂停/恢复 | `QMutex + QWaitCondition` | Worker 暂停时阻塞等待唤醒 |
| 进度报告 | 跨线程 signal/slot | Qt 自动排队连接 |
| UI 控件 | 仅 UI 线程操作 | Worker 禁止直接访问 UI 对象 |

---

## 三、UI 设计

### 3.1 主窗口布局

```
┌─────────────────────────────────────────────────────┐
│  菜单栏 (文件 / 帮助)                                │
├──────────────────────┬──────────────────────────────┤
│                      │                              │
│   📁 源文件区域       │    🎯 输出设置区域            │
│                      │                              │
│  ┌─────────────────┐ │  ┌────────────────────────┐  │
│  │ 拖拽或点击添加   │ │  │ 输出目录选择            │  │
│  │ 视频文件...      │ │  │ [浏览...]               │  │
│  └─────────────────┘ │  └────────────────────────┘  │
│                      │                              │
│  ┌─────────────────┐ │  ┌────────────────────────┐  │
│  │ video1.mp4     ✕ │ │  │ 输出格式:              │  │
│  │ video2.avi     ✕ │ │  │ ○ MP4  ○ MKV  ○ WebM  │  │
│  │ video3.mov     ✕ │ │  │ ○ AVI  ○ GIF  ○ 更多  │  │
│  └─────────────────┘ │  └────────────────────────┘  │
│                      │                              │
│  [清空列表] [添加...] │  │  [▶ 高级设置 展开/收起]    │  │
│                      │  │  ┌────────────────────┐  │  │
│                      │  │  │ 编码器: H.264 ▼     │  │  │
│                      │  │  │ 码率:   自动   ▼    │  │  │
│                      │  │  │ 分辨率: 保持原始 ▼   │  │  │
│                      │  │  │ 帧率:   保持原始 ▼   │  │  │
│                      │  │  │ 音频:   AAC ▼       │  │  │
│                      │  │  └────────────────────┘  │  │
├──────────────────────┴──────────────────────────────┤
│  ████████████████░░░░░░░░░░░░░░░░░░░░  65%          │
│  正在转换: video2.avi → video2.mp4                   │
│                                                      │
│  队列: 3 个文件  |  进度: 1/3  |  状态: 转换中...     │
│              [ ▶ 开始转换 ]  [ ⏸ 暂停 ]  [ ■ 取消 ]   │
└─────────────────────────────────────────────────────┘
```

- 窗口默认尺寸：900 × 600，可自由缩放
- 左侧面板约占 40%，右侧约占 60%

### 3.2 界面组成

| 组件 | 文件 | 职责 |
|------|------|------|
| MainWindow | `ui/MainWindow.h/cpp` | 主窗口，持有各子面板，协调总体交互 |
| FileListPanel | `ui/FileListPanel.h/cpp` | 左侧文件列表：拖拽添加、逐项删除、清空 |
| OutputConfigPanel | `ui/OutputConfigPanel.h/cpp` | 右侧：输出目录选择、格式选择、文件命名 |
| EncodeParamsPanel | `ui/EncodeParamsPanel.h/cpp` | 高级编码参数（可折叠）：编码器、码率、分辨率、帧率、音频 |
| ProgressPanel | `ui/ProgressPanel.h/cpp` | 底部：进度条、状态文本、队列进度、控制按钮 |
| TaskItemDelegate | `ui/TaskItemDelegate.h/cpp` | 文件列表项自定义绘制（图标 + 状态指示） |

---

## 四、核心模块设计

### 4.1 QueueManager（队列管理器）

```
class QueueManager : public QObject
    - tasks: QList<ConversionTask*>
    - currentIndex: int
    - state: Idle | Running | Paused

    + addTask(file, config)
    + removeTask(index)
    + start() / pause() / resume() / cancel()
    + taskList() const -> QList<ConversionTask*>

    ◆ progressUpdated(taskIndex, percent)
    ◆ taskFinished(taskIndex, status)
    ◆ allFinished()
    ◆ stateChanged(State)
```

- 内部状态受 `QReadWriteLock` 保护
- 顺序处理队列中的任务（当前任务完成后自动开始下一个）
- 暂停：通知当前 Worker 暂停后保存暂停点
- 取消：设置 Worker 停止标志，跳过后续任务

### 4.2 ConversionWorker（转换工作线程）

```
class ConversionWorker : public QThread
    - demuxer: FFmpegDemuxer
    - decoder: FFmpegDecoder
    - encoder: FFmpegEncoder
    - shouldStop: std::atomic<bool>
    - pauseMutex: QMutex
    - pauseCondition: QWaitCondition

    + run() override
    + requestStop()
    + requestPause() / requestResume()

    ◆ progressChanged(int percent)
    ◆ errorOccurred(QString message)
```

- `run()` 内部循环：读取帧 → 解码 → 编码 → 写入，每帧检查 `shouldStop`
- 暂停时在 `pauseMutex` 上 wait，恢复时 wake
- 不在 Worker 中分配 Qt 堆对象（信号/槽参数传值，不传指针）

### 4.3 转换数据流

```
输入文件 ──> [Demuxer] ──> AVPacket ──> [Decoder] ──> AVFrame
                                                        │
                                                  [FilterGraph]
                                                  (缩放/水印等,可选)
                                                        │
                                                        ▼
输出文件 <── [Muxer] <── AVPacket <── [Encoder] <── AVFrame
```

### 4.4 FFmpeg 封装层 C 接口

```c
// ffmpeg/FFmpegConversion.h

typedef struct FFConversionCtx FFConversionCtx;

// 输出配置
struct FFOutputConfig {
    int video_codec_id;   // AV_CODEC_ID_H264 等
    int audio_codec_id;   // AV_CODEC_ID_AAC 等
    int width, height;    // 0 = 保持原始
    int fps_num, fps_den; // 0/1 = 保持原始
    int64_t bitrate;      // 0 = 自动
};

typedef int (*FFProgressCallback)(float percent, void* userdata);

FFConversionCtx* ff_convert_open(const char* input, const char* output,
                                 const FFOutputConfig* config);
int ff_convert_run(FFConversionCtx* ctx, FFProgressCallback cb, void* userdata);
int ff_convert_request_stop(FFConversionCtx* ctx);
void ff_convert_close(FFConversionCtx* ctx);
const char* ff_convert_get_error(FFConversionCtx* ctx);
```

**设计意图：**
- C 接口隔离 FFmpeg 头文件依赖，Qt/C++ 业务层无需 `#include <libavformat/avformat.h>`
- 回调定期触发以更新进度，`ff_convert_run` 在每次回调时检查停止标志
- 错误信息通过 `ff_convert_get_error` 获取字符串，不抛出异常

---

## 五、错误处理

### 5.1 分层处理策略

| 层次 | 错误类型 | 处理方式 |
|------|---------|---------|
| FFmpeg 层 | 文件打不开、解码失败 | 返回错误码 + `ff_convert_get_error()` 获取描述 |
| 业务层 | 任务失败 | 记录到 `ConversionTask.status`，包装后发信号给 UI |
| UI 层 | 用户可见 | 任务列表中标记红色 ✕ 图标 + 悬停显示详情 + 继续处理后续任务 |
| 全局 | 未知异常 | try-catch 包裹 `Worker::run()`，兜底日志 |

### 5.2 任务终态

每个 `ConversionTask` 有 4 种终态：**成功 / 失败 / 已取消 / 已跳过**。

- 失败的任务不阻塞队列中后续任务的执行
- 已取消的任务对应队列中未开始处理的任务（用户取消后队列中剩余任务标记为已跳过）

---

## 六、文件结构

```
video-switch/
├── CMakeLists.txt                    # 顶层 CMake
├── README.md
├── resources/
│   ├── app.rc                        # Windows 资源文件
│   ├── app.ico                       # 应用图标
│   └── styles/
│       └── default.qss               # Qt 样式表
├── src/
│   ├── CMakeLists.txt
│   ├── main.cpp                      # 入口
│   ├── ui/
│   │   ├── MainWindow.h/cpp          # 主窗口
│   │   ├── FileListPanel.h/cpp       # 左侧：文件列表面板
│   │   ├── OutputConfigPanel.h/cpp   # 右侧：输出配置面板
│   │   ├── EncodeParamsPanel.h/cpp   # 高级编码参数（可折叠）
│   │   ├── ProgressPanel.h/cpp       # 底部：进度条 + 控制按钮
│   │   └── TaskItemDelegate.h/cpp    # 文件列表项自定义绘制
│   ├── core/
│   │   ├── ConversionTask.h/cpp      # 单个任务的数据结构
│   │   ├── QueueManager.h/cpp        # 队列调度（线程安全）
│   │   ├── ConversionWorker.h/cpp    # QThread 工作线程
│   │   └── OutputConfig.h            # 输出配置数据结构
│   └── ffmpeg/
│       ├── FFmpegTypes.h             # C 接口公共类型/配置结构体
│       ├── FFmpegConversion.h        # C 接口头文件（ff_* 函数声明）
│       ├── FFmpegConversion.cpp      # C 接口实现（调用 libav*）
│       ├── Demuxer.h/cpp             # 解封装
│       ├── Decoder.h/cpp             # 解码
│       ├── Encoder.h/cpp             # 编码
│       └── FilterGraph.h/cpp         # 可选滤镜（缩放/水印）
└── tests/
    ├── CMakeLists.txt
    └── test_ffmpeg_wrapper.cpp       # FFmpeg 封装层单元测试
```

---

## 七、构建系统与技术依赖

### 7.1 构建工具链

- **CMake 3.20+**：顶层构建管理
- **vcpkg**：Windows 下管理 FFmpeg（`vcpkg install ffmpeg:x64-windows`）
- 通过 `find_package(Qt6)` 查找 Qt，通过 `PkgConfig` 或手动指定查找 FFmpeg
- 生成单 `.exe` + 必要 DLL，后续可用 CPack 打包为 NSIS 安装包

### 7.2 技术依赖

| 依赖 | 版本 | 用途 |
|------|------|------|
| Qt | ≥ 6.5 | UI 框架、线程、QSS 样式 |
| FFmpeg | ≥ 6.0 | libavformat、libavcodec、libswscale 等编解码库 |
| CMake | ≥ 3.20 | 构建系统 |
| vcpkg | 最新 | Windows 下第三方库管理 |

---

## 八、功能规划

### 8.1 核心功能（第一期）

- 支持常见输入/输出格式：MP4、MKV、AVI、MOV、WebM、GIF
- 文件拖拽/浏览添加
- 输出目录选择
- 输出格式选择
- 高级编码参数：编码器、码率、分辨率、帧率、音频编码器
- 转换进度条（帧级精度）
- 暂停 / 恢复 / 取消
- 批量文件队列转换

### 8.2 扩展能力（后续）

- 预设场景模板（"适合微信发送"、"适合网页嵌入"）
- 视频信息分析面板（编码格式、分辨率、码率、时长等）
- 视频轻编辑：裁剪、截取片段、合并、添加水印

---

## 九、设计模式总结

| 模式 | 应用场景 |
|------|---------|
| **分层架构** | UI → Core → FFmpeg，单向依赖 |
| **外观模式** | FFmpeg C 接口封装复杂的 libav* 调用 |
| **观察者模式** | Qt 信号/槽：Worker 进度 → UI 更新 |
| **状态模式** | QueueManager 的 Idle / Running / Paused 状态转换 |
| **策略模式** | 不同编码器/格式对应不同编码策略 |
| **命令模式** | ConversionTask 封装一次转换的所有参数 |
