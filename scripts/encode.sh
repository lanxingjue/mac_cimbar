#!/usr/bin/env bash
# ═══════════════════════════════════════════════════════════════
# encode.sh — 编码文件为 cimbar 彩色码流
# 用法：./scripts/encode.sh <输入文件>
# ═══════════════════════════════════════════════════════════════

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

# 自动查找 cimbar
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

INPUT_FILE="${1:-}"
OUTPUT_DIR="${2:-}"

if [ -z "$INPUT_FILE" ]; then
    echo "用法: $0 <输入文件> [输出前缀]"
    echo ""
    echo "示例:"
    echo "  ./scripts/encode.sh  myfile.zip"
    echo "  ./scripts/encode.sh  myfile.zip  encoded_stream"
    exit 1
fi

if [ ! -f "$INPUT_FILE" ]; then
    echo "❌ 文件不存在: $INPUT_FILE"
    exit 1
fi

PREFIX="${OUTPUT_DIR:-$(basename "$INPUT_FILE")_stream_}"

echo "📄 编码: $INPUT_FILE"
echo "   输出前缀: $PREFIX"
echo ""

"$CIMBAR" --encode -i "$INPUT_FILE" -o "$PREFIX"

echo ""
echo "✅ 编码完成"
echo "   输出文件: ${PREFIX}*.png"
