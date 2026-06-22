# QRFile — 相机传文件，无需网络

> 将文件压缩后编码为彩色码流，用摄像头传输，离线解码还原。
> 
> **不用蓝牙、不用 Wi-Fi、不用 NFC、不用数据线。** 只用相机镜头。

```
┌─────────┐      播放彩色码流动画       ┌─────────┐
│  编码端  │ ────────────────────────→  │  解码端  │
│  (PC/Web)│  手机对着屏幕录             │  (PC/App)│
└─────────┘                            └─────────┘
```

基于 [libcimbar](https://github.com/sz3/libcimbar)（⭐6.1k）— 高密度彩色图标矩阵二维码。

**实测速度：852 kbps ≈ 106 KB/s**（Snapdragon 625 手机解码）

---

## 目录

1. [快速开始](#快速开始)
2. [解码脚本（推荐）](#解码脚本推荐)
3. [路线 A：拍屏 / 录屏 → 电脑解码](#路线-a拍屏--录屏--电脑解码零-app)
4. [路线 B：PWA 网页实时解码](#路线-bpwa-网页实时解码)
5. [完整命令参考](#完整命令参考)
6. [文件传输极限数据](#文件传输极限数据)
7. [架构概览](#架构概览)
8. [常见问题](#常见问题)

---

## 快速开始

### 前置条件

```bash
# macOS
brew install opencv glfw

# Ubuntu/Debian
sudo apt install libopencv-dev libglfw3-dev libgles2-mesa-dev
```

### 一键构建

```bash
# 在当前项目目录下运行
./scripts/build.sh
```

脚本会自动完成：下载 libcimbar → 打 macOS 兼容补丁 → 编译 → 安装 `cimbar` 命令到 `bin/` 目录。

### 加入 PATH（让 cimbar 命令全局可用）

```bash
# 运行一次（或加到 ~/.zshrc）
export PATH="$PATH:$(pwd)/bin"
```

### 快速验证（30 秒）

```bash
# 1. 准备测试文件
echo "Hello QRFile!" > test.txt

# 2. 编码为彩色码流图片
bin/cimbar --encode -i test.txt -o stream_

# 3. 从图片解码还原文件
mkdir -p output
bin/cimbar stream__0.png -o output/
cat output/*  2>/dev/null || cat output/109.*    # → Hello QRFile! ✅

# 4. 清理
rm -f test.txt stream__0.png && rm -rf output
```

> **注意：** 直接用 `cimbar` 命令前需要先运行 `export PATH="$PATH:$(pwd)/bin"`。
> 如果不确定，始终使用 `bin/cimbar` 或 `./scripts/decode.sh`。

---

## 解码脚本（推荐）

项目提供了两个开箱即用的解码脚本，自动处理 HEIC 转码、缩放、抽帧：

```bash
# decode.sh — 通用解码（支持图片/视频/目录）
./scripts/decode.sh 照片.heic           # iPhone 照片
./scripts/decode.sh 录屏.mov            # 录屏视频
./scripts/decode.sh 码流.png            # 命令生成的码流
./scripts/decode.sh 输入 -o 输出目录/    # 指定输出目录

# decode_from_video.sh — 视频专用解码
./scripts/decode.sh 录屏.mp4
```

脚本会自动：
- HEIC → PNG 转码
- **缩放到 1024×1024**（不解码失败的关键步骤）
- 视频自动抽帧 + 缩放

---

## 路线 A：拍屏 / 录屏 → 电脑解码（零 App）

> **适合场景：** 电脑 A 有文件传给电脑 B，都不联网。用手机拍照或录像当"u盘"。

### 两种方式

| 方式 | 适合 | 文件上限 |
|:---|:---|:---:|
| **拍一张照片** | 小文件（< 7.5KB）：密码、短文本、配置 | ~7.5 KB |
| **录一段视频** | 大文件（> 7.5KB）：文档、图片、压缩包 | 33 MB |

### 完整流程（大文件 — 录像）

```
电脑 A（编码端）             手机（传输媒介）          电脑 B（解码端）
─────────────────          ──────────────          ─────────────────
1. 打开 cimbar.org
2. 选择文件 → 编码
3. 全屏播放动画码流
                       4. 手机录像 (15~30秒)
                                                     5. 视频传到电脑
                                                     6. 一键解码
                                                     7. 得到文件 🎉
```

### 第 1 步：编码（电脑 A）

**网页版（推荐）：**
1. 浏览器打开 [https://cimbar.org](https://cimbar.org)
2. 点击"Choose File"，选择文件
3. 点击"Encode"，全屏播放

**命令行：**
```bash
cimbar --encode -i 你的文件.zip -o 码流_
```

### 第 2 步：手机拍/录

**小文件（拍一张照片）：**
- iPhone 拍 HEIC 照片
- Android 拍 JPG/PNG

**大文件（录视频）：**
- 打开相机 → 录像模式
- 码流占满屏幕，拍 15~30 秒
- 光线充足，手机拿稳

### 第 3 步：解码（电脑 B）

**通用解码脚本（推荐）：**
```bash
# 一张照片（自动处理 HEIC 转码 + 缩放 1024×1024）
./scripts/decode.sh 照片.heic

# 一段录屏视频（自动抽帧 + 缩放 + 解码）
./scripts/decode.sh 录屏.mov

# 指定输出目录
./scripts/decode.sh 照片.heic -o ./还原结果/
```

**手动解码（如果你想看每一步）：**
```bash
# ─── 如果是 iPhone HEIC 照片 ───
# 1. HEIC → PNG
sips -s format png 照片.heic --out 照片.png

# 2. 缩放到 1024×1024（关键！不解码失败）
sips -z 1024 1024 照片.png --out 照片_缩放.png

# 3. 解码
cimbar 照片_缩放.png -o 还原/
ls -lh 还原/

# ─── 如果是录屏视频 ───
# 1. 抽帧并缩放
ffmpeg -i 录屏.mov -vf "fps=5,scale=1024:1024:force_original_aspect_ratio=1:crop=1024:1024" 帧/帧_%04d.png

# 2. 解码
cimbar 帧/*.png -o 还原/
ls -lh 还原/
```

### 实际效果

| 文件大小（压缩后） | 需要时间 | 需要帧数 |
|:---|:---|:---|
| < 7.5 KB | 0.1 秒 | 1 帧 |
| 100 KB | ~2 秒 | ~14 帧 |
| 1 MB | ~15 秒 | ~135 帧 |
| 10 MB | ~2 分钟 | ~1350 帧 |
| 33 MB （上限） | ~7 分钟 | ~4450 帧 |

---

## 路线 B：PWA 网页实时解码

> **适合场景：** 给别人用、跨平台（iOS/Android），浏览器打开即扫，无需安装 App。

### 架构

```
┌──────────┐     播放动画码流     ┌──────────────────┐
│  编码端   │ ────────────────→  │  手机浏览器 PWA   │
│ (cimbar) │                     │  getUserMedia()  │
│          │                     │  → WASM 解码     │
└──────────┘                     │  → 文件保存       │
                                 └──────────────────┘
```

### 技术栈

- **前端：** `web/index.html` — 摄像头调用 + 解码 UI + 文件保存
- **解码引擎：** libcimbar 的 `cimbar_js` 编译为 WASM
- **PWA 支持：** `manifest.json` + `sw.js` — 离线可用

### 状态

| 组件 | 状态 |
|------|------|
| PWA 前端 UI | ✅ 已完成 |
| 摄像头调用 | ✅ 已完成 |
| WASM 解码器 | 🔜 待编译（需 Emscripten + OpenCV WASM） |
| 实时解码渲染 | 🔜 待集成 |

WASM 编译步骤（需要 Emscripten SDK）：
```bash
# 安装 Emscripten
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk && ./emsdk install latest && ./emsdk activate latest

# 编译 cimbar_js 为 WASM
cd third_party/libcimbar
USE_WASM=1 cmake . -DOPENCV_DIR=/path/to/opencv-wasm
make -j7 cimbar_js
```

---

## 完整命令参考

### cimbar（libcimbar 解码器）

```bash
cimbar [选项] <输入图片...>

选项：
  -n, --encode              编码模式（默认是解码）
  -i, --in FILE             编码：输入文件
  -o, --out DIR             输出目录
  -m, --mode MODE           选择模式 [B, Bm, Bu, 4C]（默认 B）
  -z, --compression N       压缩级别 0-22（默认 16）
      --no-fountain         禁用喷泉码（单帧模式）
      --no-deskew           跳过透视校正
      --undistort           启用畸变校正
      --preprocess N        锐化滤镜 -1=自动 0=关 1=开

示例：
  # 编码
  cimbar --encode -i file.txt -o output_prefix

  # 解码（单帧）
  cimbar frame.png -o output/

  # 解码（多帧，喷泉码自动重组）
  cimbar frames/*.png -o output/

  # 解码（从 stdin 读图片列表）
  ls frames/*.png | cimbar -o output/
```

### qrfile 解码脚本

```bash
./scripts/decode.sh <输入> [选项]

输入:
  照片.heic                iPhone 拍摄的码流（自动转 PNG + 缩放）
  照片.png                 手机/相机拍摄的码流（自动缩放）
  录屏.mp4 / .mov          录屏视频（自动抽帧 + 缩放）
  目录/                    已经抽好帧的目录

选项:
  -o, --output DIR         指定输出目录（默认 ./output）
  --keep-frames            保留临时帧（默认自动清理）
```

### qrfile 编码脚本

```bash
./scripts/encode.sh <输入文件> [输出前缀]

示例:
  ./scripts/encode.sh 文档.zip               # 输出: 文档.zip_stream__0.png
  ./scripts/encode.sh 文档.zip 码流_          # 输出: 码流__0.png
```

---

## 文件传输极限数据

### 单帧规格

| 参数 | 值 |
|------|-----|
| 帧分辨率 | 1024 × 1024 px |
| Tile 大小 | 8×8 px + 1px 间距 |
| 数据区 Tile 数 | 12,400 个 |
| 每 Tile 编码 | 6 bit（4b 形状 + 2b 颜色） |
| 单帧原始容量 | 9,300 字节 |
| 纠错后容量 | ~7,500 字节 |
| 纠错等级 | 30/155（Reed-Solomon） |

### 系统极限

| 参数 | 极限值 |
|:---|:---:|
| 单文件上限 | **33 MB**（wirehair 喷泉码限制） |
| 分片扩展后 | **不限**（分片协议突破） |
| 实测吞吐 | **852 kbps (~106 KB/s)** |
| 理论峰值 (beta) | **>1 Mbps**（模式 S） |
| 推荐最低解码分辨率 | 700×700 px |

---

## 架构概览

详见 [`ARCHITECTURE.md`](ARCHITECTURE.md)，这里只给一页摘要：

```
┌────────────────────────────────────────────────────────────┐
│                    应用层                                   │
│  ┌──────────────┐          ┌──────────────────────┐        │
│  │  发送端 (Tx)  │  视觉信道  │   接收端 (Rx)        │        │
│  │  文件 → 压缩 → │ ───────→ │  摄像头 → 解码 → 文件 │        │
│  │  喷泉码 → 渲染 │          │                     │        │
│  └──────────────┘          └──────────────────────┘        │
├────────────────────────────────────────────────────────────┤
│                    管线层                                    │
│  ┌────────────────────────────────────────────────────┐    │
│  │  编码: zstd → 分片 → wirehair → RS → tile映射       │    │
│  │  解码: tile识别 → RS → wirehair → 分片合并 → zstd   │    │
│  └────────────────────────────────────────────────────┘    │
├────────────────────────────────────────────────────────────┤
│                    核心库                                    │
│  ┌──────┐ ┌────────┐ ┌────────┐ ┌────────┐ ┌────────┐   │
│  │ zstd │ │wirehair│ │libcorr.│ │OpenCV  │ │ GLFW   │   │
│  └──────┘ └────────┘ └────────┘ └────────┘ └────────┘   │
└────────────────────────────────────────────────────────────┘
```

---

## 常见问题

### ❓ 一张图能传 33MB 吗？

**不能。** 一张 1024×1024 的 cimbar 图只能装约 **7,500 字节**。33MB 是喷泉码多帧组合的总容量上限。编码器会生成几十到几千张图（帧），解码器收集足够多的"不同帧"后重组还原。

### ❓ 必须录满全部帧吗？

**不需要。** 喷泉码（Fountain Code）的设计就是让你可以丢帧。只要收集到超过阈值的**不同帧**（不需要顺序），就能完整还原。丢了 30% 的帧照样能解。

### ❓ 手机一定要用特定 App 吗？

**路线 A 不需要。** 任何手机的相机录像功能就行。录完把视频传到电脑解码。

路线 B 需要一个浏览器（Chrome/Safari 均可），不需要安装 App。

### ❓ 路线 A 和 B 的区别？

| | 路线 A（录屏） | 路线 B（PWA） |
|:---|:---|:---|
| 手机端 | 任何手机的相机 | 浏览器打开网页 |
| 实时反馈 | ❌ 无进度提示 | ✅ 实时进度 |
| 开发量 | 零 | 需要编译 WASM |
| 适用 | 自己用、应急 | 给别人用、产品 |

### ❓ 速度为什么是 106KB/s？

瓶颈在**手机摄像头的帧率**（通常 30fps）和**解码器的处理速度**。libcimbar 在 Snapdragon 625（2016 年的中端芯片）上就能达到这个速度。现代芯片理论上更快。

### ❓ iPhone 拍的照片解码不出来？

iPhone 拍的 HEIC 照片分辨率太高（4032×3024），cimbar 码在照片里只占一小块。需要用 `sips` 缩放到 **1024×1024**：

```bash
# 用我们的脚本（自动处理）
./scripts/decode.sh 照片.heic

# 或手动
sips -s format png 照片.heic --out temp.png        # HEIC → PNG
sips -z 1024 1024 temp.png --out 缩放后.png          # 缩放 1024x1024
cimbar 缩放后.png -o 还原/                           # 解码
```

不缩放的话 cimbar 找不到码。

### ❓ 如何在 macOS 上编码？

macOS 缺少 GLES3 头文件，`cimbar_send`（窗口播放）编不过。用以下替代方案：
- **网页版**：https://cimbar.org（推荐，功能完整）
- **CLI 输出 PNG**：`cimbar --encode -i file.txt -o output_`

---

## 项目文件结构

```
qrfile/
├── README.md                    ← 本文档
├── ARCHITECTURE.md              ← 架构设计文档
├── CMakeLists.txt               ← 构建配置
│
├── bin/                         ← 编译产物（cimbar 命令放这里）
│
├── src/
│   ├── core/                    ← 核心类型 (types.h, config.h)
│   ├── encoder/                 ← 编码管线 + 分片协议
│   ├── decoder/                 ← 解码管线 + 帧捕获
│   ├── main_encode.cc           ← 编码 CLI（开发中）
│   └── main_decode.cc           ← 解码 CLI（开发中）
│
├── scripts/
│   ├── build.sh                 ← 🔥 一键构建（下载 + 打补丁 + 编译 + 安装）
│   ├── decode.sh                ← 🔥 通用解码（图片/视频/目录，自动缩放）
│   ├── decode_from_video.sh     ← 视频专用解码
│   ├── encode.sh                ← 编码
│   └── route_a_demo.sh          ← 全流程演示
│
├── web/                         ← 路线 B：PWA 前端
│   ├── index.html               ← 摄像头 + 解码 UI
│   ├── manifest.json             ← PWA 配置
│   └── sw.js                    ← Service Worker
│
├── tests/
│   └── test_pipeline.cc          ← 分片协议测试
│
└── third_party/
    └── libcimbar/                ← 核心引擎（编译产物在 build/ 下）
```

---

## 许可证

- 本项目自定义代码：MIT
- libcimbar（核心引擎）：MPL-2.0
- 依赖库：MIT / BSD / Apache / zlib

---

*QRFile — 传输不是问题，电网才是。*
