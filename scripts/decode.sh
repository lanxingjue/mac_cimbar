#!/usr/bin/env bash
# ═══════════════════════════════════════════════════════════════
# decode.sh — 通用解码脚本
# 支持：HEIC / PNG / JPG / MP4 / MOV / 文件夹
#
# 用法：
#   ./scripts/decode.sh 照片.heic               # iPhone 拍的单张码流
#   ./scripts/decode.sh 照片.png                # PNG 照片
#   ./scripts/decode.sh 码流__0.png             # 命令生成的码流（直接解码）
#   ./scripts/decode.sh 录屏.mp4                # 录屏视频
#   ./scripts/decode.sh 录屏.mov                # iPhone 录屏
#   ./scripts/decode.sh ./帧文件夹/              # 已经抽好帧的目录
#   ./scripts/decode.sh 照片.heic -o 输出目录    # 指定输出目录
# ═══════════════════════════════════════════════════════════════

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

# ─── 查找 cimbar ──────────────────────────────────────────────
CIMBAR=""
for candidate in "$PROJECT_DIR/bin/cimbar" "$PROJECT_DIR/third_party/libcimbar/build/build/src/exe/cimbar/cimbar"; do
    if [ -x "$candidate" ]; then
        CIMBAR="$candidate"
        break
    fi
done
if [ -z "$CIMBAR" ]; then
    echo "❌ 未找到 cimbar，请先运行 ./scripts/build.sh"
    exit 1
fi

# ─── 默认参数 ─────────────────────────────────────────────────
INPUT=""
OUTPUT_DIR="$PROJECT_DIR/output"
FRAMES_DIR=""
KEEP_FRAMES=false

# ─── 解析参数 ─────────────────────────────────────────────────
while [ $# -gt 0 ]; do
    case "$1" in
        -o|--output)
            OUTPUT_DIR="$2"
            shift 2
            ;;
        --keep-frames)
            KEEP_FRAMES=true
            shift
            ;;
        -h|--help)
            head -30 "$0"
            exit 0
            ;;
        *)
            if [ -z "$INPUT" ]; then
                INPUT="$1"
            fi
            shift
            ;;
    esac
done

if [ -z "$INPUT" ]; then
    echo "用法: ./scripts/decode.sh <输入文件或目录> [选项]"
    echo ""
    echo "输入支持:"
    echo "  .heic .HEIC     iPhone 拍摄的码流照片（自动缩放）"
    echo "  .png  .PNG      码流截图（自动缩放）"
    echo "  .jpg  .jpeg     码流照片（自动缩放）"
    echo "  .mp4  .mov      录屏视频（自动抽帧+缩放）"
    echo "  目录/            已经抽好帧的目录"
    echo ""
    echo "选项:"
    echo "  -o, --output DIR   输出目录（默认: ./output）"
    echo "  --keep-frames      保留抽出的帧（默认自动清理）"
    exit 1
fi

# ─── 判断输入类型 ─────────────────────────────────────────────
EXT="${INPUT##*.}"
EXT_LOWER="$(echo "$EXT" | tr '[:upper:]' '[:lower:]')"

# 临时工作目录
WORK_DIR="$PROJECT_DIR/.decode_work_$$"

cleanup() {
    if [ "$KEEP_FRAMES" = false ] && [ -d "$WORK_DIR" ]; then
        rm -rf "$WORK_DIR"
    fi
}
trap cleanup EXIT

# ═══════════════════════════════════════════════════════════════
# 模式 1：目录 — 直接解码目录里的 PNG
# ═══════════════════════════════════════════════════════════════

if [ -d "$INPUT" ]; then
    echo "📁 输入是目录: $INPUT"
    mkdir -p "$OUTPUT_DIR"
    "$CIMBAR" "$INPUT"/*.png -o "$OUTPUT_DIR/" 2>&1
    RET=$?
    echo ""
    if [ $RET -eq 0 ] && [ -n "$(ls -A "$OUTPUT_DIR" 2>/dev/null)" ]; then
        echo "✅ 解码成功！"
        ls -lh "$OUTPUT_DIR/"
    else
        echo "❌ 解码失败，目录中可能没有有效的码流图片"
    fi
    exit $RET
fi

# ═══════════════════════════════════════════════════════════════
# 模式 2：视频文件 — 抽帧 → 缩放 → 解码
# ═══════════════════════════════════════════════════════════════

if [ "$EXT_LOWER" = "mp4" ] || [ "$EXT_LOWER" = "mov" ] || [ "$EXT_LOWER" = "avi" ] || [ "$EXT_LOWER" = "mkv" ]; then
    echo "🎬 输入是视频: $INPUT"
    echo ""

    # 检查 ffmpeg
    if ! command -v ffmpeg &>/dev/null; then
        echo "❌ 需要 ffmpeg，安装: brew install ffmpeg"
        exit 1
    fi

    mkdir -p "$WORK_DIR/frames"

    # 获取视频时长
    DURATION=$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$INPUT" 2>/dev/null || echo "?")
    printf "⏱  时长: %.1f 秒\n" "$DURATION" 2>/dev/null || echo "⏱  时长: ?"

    echo "─── 第 1 步：抽帧并缩放到 1024×1024 ───"
    # -vf "fps=5,scale=1024:1024:force_original_aspect_ratio=1|crop=1024:1024"
    # 先按 5fps 抽帧，再缩放到 1024×1024（居中裁剪保持比例）
    ffmpeg -v error -stats -i "$INPUT" \
        -vf "fps=5,scale=1024:1024:force_original_aspect_ratio=1:crop=1024:1024" \
        "$WORK_DIR/frames/frame_%04d.png"

    FRAME_COUNT=$(ls "$WORK_DIR/frames/"*.png 2>/dev/null | wc -l)
    echo "   抽了 $FRAME_COUNT 帧"

    if [ "$FRAME_COUNT" -eq 0 ]; then
        echo "❌ 没有抽到帧，请检查视频"
        exit 1
    fi

    echo ""
    echo "─── 第 2 步：解码 ───"
    mkdir -p "$OUTPUT_DIR"
    "$CIMBAR" "$WORK_DIR/frames/"*.png -o "$OUTPUT_DIR/" 2>&1
    RET=$?

    echo ""
    if [ $RET -eq 0 ] && [ -n "$(ls -A "$OUTPUT_DIR" 2>/dev/null)" ]; then
        echo "✅ 解码成功！"
        ls -lh "$OUTPUT_DIR/"
    else
        echo "❌ 解码失败"
        echo "   可能原因：录屏太短、码流不清晰、或视频里没有有效的码"
        RET=1
    fi

    if [ "$KEEP_FRAMES" = true ]; then
        echo ""
        echo "   帧保留在: $WORK_DIR/frames/"
    fi

    exit $RET
fi

# ═══════════════════════════════════════════════════════════════
# 模式 3：图片文件 — 缩放 → 解码
# ═══════════════════════════════════════════════════════════════

if [ "$EXT_LOWER" = "png" ] || [ "$EXT_LOWER" = "jpg" ] || [ "$EXT_LOWER" = "jpeg" ] || [ "$EXT_LOWER" = "heic" ]; then
    echo "🖼  输入是图片: $INPUT"
    echo ""

    mkdir -p "$WORK_DIR"

    # 获取原始尺寸
    WIDTH=$(sips -g pixelWidth "$INPUT" 2>/dev/null | awk '/pixelWidth:/{print $2}')
    HEIGHT=$(sips -g pixelHeight "$INPUT" 2>/dev/null | awk '/pixelHeight:/{print $2}')
    echo "   原始尺寸: ${WIDTH:-?} × ${HEIGHT:-?}"

    # 目标文件
    TARGET="$WORK_DIR/decode_target.png"

    # 如果是 HEIC，先转 PNG
    if [ "$EXT_LOWER" = "heic" ]; then
        echo "   转码: HEIC → PNG"
        sips -s format png "$INPUT" --out "$TARGET" &>/dev/null
        INPUT_FOR_RESIZE="$TARGET"
    else
        INPUT_FOR_RESIZE="$INPUT"
    fi

    # 检查尺寸
    W2=$(sips -g pixelWidth "$INPUT_FOR_RESIZE" 2>/dev/null | awk '/pixelWidth:/{print $2}')
    H2=$(sips -g pixelHeight "$INPUT_FOR_RESIZE" 2>/dev/null | awk '/pixelHeight:/{print $2}')

    if [ "$W2" = "1024" ] && [ "$H2" = "1024" ]; then
        # 已经是 1024×1024，直接解码
        echo "   尺寸已是 1024×1024，直接解码"
        TARGET="$INPUT_FOR_RESIZE"
    else
        # 缩放到 1024×1024（关键步骤！）
        echo "   缩放: ${W2}×${H2} → 1024×1024"
        sips -z 1024 1024 "$INPUT_FOR_RESIZE" --out "$TARGET" &>/dev/null
    fi

    echo ""
    echo "─── 解码 ───"
    mkdir -p "$OUTPUT_DIR"
    "$CIMBAR" "$TARGET" -o "$OUTPUT_DIR/" 2>&1
    RET=$?

    echo ""
    if [ $RET -eq 0 ] && [ -n "$(ls -A "$OUTPUT_DIR" 2>/dev/null)" ]; then
        echo "✅ 解码成功！"
        ls -lh "$OUTPUT_DIR/"
    else
        echo "❌ 没有解码出文件"
        echo "   可能原因："
        echo "   - 照片里没有 cimbar 码"
        echo "   - 码太小或角度太偏"
        echo "   - 需要先裁剪再缩放（见: sips --cropToHeightWidth）"
        RET=1
    fi

    exit $RET
fi

# ═══════════════════════════════════════════════════════════════
# 不识别的格式
# ═══════════════════════════════════════════════════════════════

echo "❌ 不支持的格式: .$EXT"
echo "   支持的输入: .heic .png .jpg .mp4 .mov .avi .mkv 或目录"
exit 1
