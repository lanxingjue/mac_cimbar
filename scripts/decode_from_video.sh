#!/usr/bin/env bash
# ═══════════════════════════════════════════════════════════════
# decode_from_video.sh — 路线 A 核心解码脚本
# 用途：从录屏视频中抽帧并用 cimbar 解码还原文件
# 用法：
#   ./scripts/decode_from_video.sh 录屏.mp4
#   ./scripts/decode_from_video.sh 录屏.mp4 ./output_dir
# ═══════════════════════════════════════════════════════════════

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

# 寻找 cimbar 命令
CIMBAR=""
for candidate in "$PROJECT_DIR/bin/cimbar" "$PROJECT_DIR/third_party/libcimbar/build/build/src/exe/cimbar/cimbar"; do
    if [ -x "$candidate" ]; then
        CIMBAR="$candidate"
        break
    fi
done

if [ -z "$CIMBAR" ]; then
    echo "❌ 未找到 cimbar 解码器！"
    echo "   请先运行: ./scripts/build.sh"
    exit 1
fi

# 临时目录（使用当前项目目录避免权限问题）
FRAMES_DIR="$PROJECT_DIR/.frames_$$"
OUTPUT_DIR="${2:-$PROJECT_DIR/output}"

# ─── 帮助 ─────────────────────────────────────────────────────

if [ $# -lt 1 ]; then
    echo "用法: $0 <录屏视频.mp4> [输出目录]"
    echo ""
    echo "步骤："
    echo "  1. 用手机/相机录制屏幕上的 cimbar 码动画 (10~30秒)"
    echo "  2. 把视频传到电脑"
    echo "  3. 运行: $0 录屏.mp4"
    echo ""
    echo "选项："
    echo "  --help     显示此帮助"
    exit 1
fi

if [ "${1:-}" = "--help" ]; then
    sed -n '2,15p' "$0"
    exit 0
fi

VIDEO="$1"

# ─── 检查输入 ──────────────────────────────────────────────────

if [ ! -f "$VIDEO" ]; then
    echo "❌ 视频文件不存在: $VIDEO"
    exit 1
fi

# ─── 检查 ffmpeg ──────────────────────────────────────────────

if ! command -v ffmpeg &>/dev/null; then
    echo "❌ 未找到 ffmpeg"
    echo "   请安装: brew install ffmpeg 或 apt install ffmpeg"
    exit 1
fi

# ─── 主流程 ─────────────────────────────────────────────────────

echo "═══════════════════════════════════════════════"
echo " QRFile — 路线 A：从视频解码"
echo "═══════════════════════════════════════════════"
echo ""

# 获取视频信息
DURATION=$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$VIDEO" 2>/dev/null || echo "?")
echo "📹 视频: $VIDEO"
printf "⏱  时长: %.1f 秒\n" "$DURATION" 2>/dev/null || echo "⏱  时长: ?"

echo ""
echo "─── 第 1 步：从视频中抽帧并缩放到 1024×1024 ───"
mkdir -p "$FRAMES_DIR"
EXTRACT_FPS=5
echo "   抽帧率: ${EXTRACT_FPS}fps"
echo "   自动缩放到 1024×1024（兼容 iPhone 拍摄）"
ffmpeg -v error -stats -i "$VIDEO" \
    -vf "fps=$EXTRACT_FPS,scale=1024:1024:force_original_aspect_ratio=1:crop=1024:1024" \
    "$FRAMES_DIR/frame_%04d.png"

FRAME_COUNT=$(ls "$FRAMES_DIR"/*.png 2>/dev/null | wc -l)
echo "   抽取了 $FRAME_COUNT 帧"

if [ "$FRAME_COUNT" -eq 0 ]; then
    echo "❌ 未抽到任何帧，请检查视频文件"
    rm -rf "$FRAMES_DIR"
    exit 1
fi

echo ""
echo "─── 第 2 步：解码 ───"
mkdir -p "$OUTPUT_DIR"
echo "   解码器: $CIMBAR"
echo ""

# cimbar 支持两种输入方式：
#   1. 直接传图片路径: cimbar frame_*.png -o output/
#   2. 通过 stdin 传:  ls frame_*.png | cimbar -o output/
# 方式 1 更直接
"$CIMBAR" "$FRAMES_DIR"/*.png -o "$OUTPUT_DIR/"
RET=$?

echo ""
if [ $RET -eq 0 ]; then
    echo "✅ 解码成功！"
    echo ""
    echo "   输出文件:"
    ls -lh "$OUTPUT_DIR/" 2>/dev/null | grep -v "^total" | grep -v "^$" | sed 's/^/     /'

    # 清理临时帧（成功才清理）
    rm -rf "$FRAMES_DIR"
else
    echo "⚠️  解码器退出码: $RET"
    echo "   可能原因:"
    echo "   - 录屏时间太短（没拍到足够多的帧）"
    echo "   - 视频不清晰（码流没对准/模糊）"
    echo "   - 帧数不够（尝试提高抽帧率到 10fps）"
    echo ""
    echo "   临时帧保留在: $FRAMES_DIR"
    echo "   可手动删除:   rm -rf $FRAMES_DIR"
fi

echo ""
echo "═══════════════════════════════════════════════"
echo " 完成"
echo "═══════════════════════════════════════════════"
