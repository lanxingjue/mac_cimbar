#!/usr/bin/env bash
# ═══════════════════════════════════════════════════════════════
# 路线 A 完整演示：文件 → 编码 → 解码 → 验证
# ═══════════════════════════════════════════════════════════════
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
# 自动查找 cimbar 二进制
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

echo "╔══════════════════════════════════════════════════════╗"
echo "║          QRFile 路线 A 完整流程演示                 ║"
echo "╚══════════════════════════════════════════════════════╝"
echo ""

# ──────────────── 1. 准备测试文件 ────────────────
echo "───────────────────────────────────────────────"
echo "📦 第 1 步：准备测试文件（模拟你要传的文件夹）"
echo "───────────────────────────────────────────────"
TEST_DIR="$PROJECT_DIR/demo_demo"
rm -rf "$TEST_DIR"
mkdir -p "$TEST_DIR"/files

# 创建几个模拟文件
echo 'console.log("app v1.0");' > "$TEST_DIR/files/app.js"
echo '<html><body><h1>Hello</h1></body></html>' > "$TEST_DIR/files/index.html"
echo 'body { color: red; }' > "$TEST_DIR/files/style.css"
echo '{"version":"1.0"}' > "$TEST_DIR/files/config.json"

# 打包
zip -rj "$TEST_DIR/package.zip" "$TEST_DIR/files/" 2>/dev/null
echo "   原始文件夹大小: $(du -sh "$TEST_DIR/files" | cut -f1)"
echo "   压缩包大小:     $(ls -lh "$TEST_DIR/package.zip" | awk '{print $5}')"
echo ""

# ──────────────── 2. 编码 ────────────────
echo "───────────────────────────────────────────────"
echo "🎨 第 2 步：编码 → 生成彩色码流 PNG"
echo "───────────────────────────────────────────────"
echo "   命令: $CIMBAR --encode -i package.zip -o stream_"
echo "   原理: 文件 → zstd压缩 → 喷泉码 → RS纠错 → 彩色Tile → PNG"
echo ""

mkdir -p "$TEST_DIR/encoded"
"$CIMBAR" --encode -i "$TEST_DIR/package.zip" -o "$TEST_DIR/encoded/stream_" 2>&1 | grep -v "^$"

FRAME_COUNT=$(ls "$TEST_DIR/encoded/"*.png 2>/dev/null | wc -l)
echo "   生成了 $FRAME_COUNT 帧彩色码流图片"
echo "   每张图片: 1024×1024 像素, 彩色 tile 矩阵"
echo ""

# ──────────────── 3. 解码 ────────────────
echo "───────────────────────────────────────────────"
echo "🔍 第 3 步：解码 → 从图片还原文件"
echo "───────────────────────────────────────────────"
echo "   命令: $CIMBAR stream_*.png -o output/"
echo "   原理: PNG → tile识别 → RS纠错 → 喷泉码重组 → zstd解压"
echo ""

mkdir -p "$TEST_DIR/decoded"
"$CIMBAR" "$TEST_DIR/encoded/"*.png -o "$TEST_DIR/decoded/" 2>&1 | grep -v "^$"

echo ""
echo "   解码输出:"
ls -lh "$TEST_DIR/decoded/"

# ──────────────── 4. 验证 ────────────────
echo ""
echo "───────────────────────────────────────────────"
echo "✅ 第 4 步：验证一致性"
echo "───────────────────────────────────────────────"

ORIGINAL_HASH=$(shasum -a 256 "$TEST_DIR/package.zip" | cut -d' ' -f1)
DECODED_FILE=$(ls "$TEST_DIR/decoded/"*)
DECODED_HASH=$(shasum -a 256 "$DECODED_FILE" | cut -d' ' -f1)

echo "   原始文件 SHA256: $ORIGINAL_HASH"
echo "   解码文件 SHA256: $DECODED_HASH"

if [ "$ORIGINAL_HASH" = "$DECODED_HASH" ]; then
    echo ""
    echo "    🎉 完美还原！文件完全一致！"
else
    echo ""
    echo "    ❌ 文件不一致！请检查"
    exit 1
fi

# ──────────────── 5. 路线 A 实战指南 ────────────────
echo ""
echo "╔══════════════════════════════════════════════════════╗"
echo "║    📱 路线 A 实战：录屏 → PC 解码                  ║"
echo "╚══════════════════════════════════════════════════════╝"
echo ""
echo "场景：你的电脑 A 有文件要传给电脑 B，两机都不联网"
echo ""
echo "【编码端 — 电脑 A】"
echo "  a) 打开浏览器访问: https://cimbar.org"
echo "  b) 选择你的文件，点击 Encode"
echo "  c) 全屏播放彩色码流动画"
echo ""
echo "【录屏端 — 手机】"
echo "  d) 用手机相机对准屏幕录制视频（10~30秒）"
echo "     - 确保码流占满屏幕"
echo "     - 保持手机稳定"
echo "     - 光线充足"
echo ""
echo "【解码端 — 电脑 B】"
echo "  e) 把录屏视频传到电脑 B"
echo "  f) 运行解码命令："
echo "     ffmpeg -i 录屏.mp4 -vf fps=5 frames/frame_%04d.png"
echo "     ls frames/*.png | cimbar -o output/"
echo "  g) 到 output/ 目录取还原的文件"
echo ""
echo "注意：libcimbar 的喷泉码特性"
echo "  ✅ 不需要录到全部帧"
echo "  ✅ 帧顺序错乱也没关系"
echo "  ✅ 丢了一半帧也能还原"
echo "  ❌ 唯一要求：录到足够多的"不同帧""
echo ""

# 清理
rm -rf "$TEST_DIR"
echo "（演示临时文件已清理）"
