#!/usr/bin/env bash
# ═══════════════════════════════════════════════════════════════
# QRFile 一键构建脚本
# 用法: ./scripts/build.sh
#
# 功能:
#   1. 自动检测操作系统和依赖
#   2. 下载/更新 libcimbar
#   3. 打 macOS 兼容补丁
#   4. 编译 cimbar + cimbar_extract
#   5. 安装 cimbar 命令到 PATH
# ═══════════════════════════════════════════════════════════════

set -euo pipefail

# ─── 颜色 ──────────────────────────────────────────────────────
RED='\033[0;31m'; GREEN='\033[0;32m'; YELLOW='\033[1;33m'
CYAN='\033[0;36m'; NC='\033[0m'
info()  { echo -e "${CYAN}❖${NC} $1"; }
ok()    { echo -e "${GREEN}✅${NC} $1"; }
warn()  { echo -e "${YELLOW}⚠️ $1${NC}"; }
err()   { echo -e "${RED}❌ $1${NC}" >&2; }

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
LIBCIMBAR_DIR="$PROJECT_DIR/third_party/libcimbar"
BUILD_DIR="$LIBCIMBAR_DIR/build"
INSTALL_DIR="$PROJECT_DIR/bin"

# ═══════════════════════════════════════════════════════════════
# 第 1 步：检测平台和依赖
# ═══════════════════════════════════════════════════════════════

detect_platform() {
    info "检测系统环境..."

    if [[ "$(uname)" == "Darwin" ]]; then
        PLATFORM="macos"
        ok "macOS $(sw_vers -productVersion)"

        # 设置 PKG_CONFIG_PATH
        export PKG_CONFIG_PATH="${PKG_CONFIG_PATH:-}"
        for p in /opt/homebrew/lib/pkgconfig /opt/homebrew/opt/opencv/lib/pkgconfig; do
            if [ -d "$p" ]; then
                PKG_CONFIG_PATH="$p:$PKG_CONFIG_PATH"
            fi
        done
        export PKG_CONFIG_PATH

        # 检查依赖
        local missing=0
        for pkg in opencv4 glfw3; do
            if pkg-config --exists "$pkg" 2>/dev/null; then
                ok "$pkg $(pkg-config --modversion "$pkg")"
            else
                warn "$pkg not found (try: brew install $pkg)"
                missing=$((missing + 1))
            fi
        done

        if [ "$missing" -gt 0 ]; then
            err "请先安装缺失的依赖"
            exit 1
        fi

    elif [[ "$(uname)" == "Linux" ]]; then
        PLATFORM="linux"
        ok "Linux $(uname -m)"
        # Linux 上 pkg-config 通常直接可用
    else
        PLATFORM="other"
        warn "未测试的平台: $(uname)"
    fi
}

# ═══════════════════════════════════════════════════════════════
# 第 2 步：下载 libcimbar
# ═══════════════════════════════════════════════════════════════

fetch_libcimbar() {
    if [ -d "$LIBCIMBAR_DIR/.git" ]; then
        info "libcimbar 已存在，跳过下载"
    else
        info "下载 libcimbar..."
        mkdir -p "$(dirname "$LIBCIMBAR_DIR")"
        git clone --depth 1 https://github.com/sz3/libcimbar.git "$LIBCIMBAR_DIR"
        ok "libcimbar 下载完成"
    fi
}

# ═══════════════════════════════════════════════════════════════
# 第 3 步：打 macOS 兼容补丁
# ═══════════════════════════════════════════════════════════════

apply_patches() {
    if [ "$PLATFORM" != "macos" ]; then
        info "非 macOS 平台，跳过补丁"
        return
    fi

    info "应用 macOS 兼容补丁..."

    local patched=0

    # 补丁 1: wirehair/gf256.h — Apple Silicon 兼容
    local GF256_H="$LIBCIMBAR_DIR/src/third_party_lib/wirehair/gf256.h"
    if grep -q "__aarch64__" "$GF256_H" 2>/dev/null; then
        ok "补丁 1 (wirehair ARM) 已应用，跳过"
    else
        # 添加 __aarch64__ 到 GF256_TARGET_MOBILE
        sed -i '' 's/defined(__powerpc__) || defined(__s390__)/defined(__powerpc__) || defined(__s390__) || defined(__aarch64__)/' "$GF256_H"
        # 阻止 LINUX_ARM 在 macOS 上定义
        sed -i '' 's/!defined IOS/!defined IOS \&\& !defined(__APPLE__)/' "$GF256_H"
        ok "补丁 1 (wirehair ARM) 已应用"
        patched=$((patched + 1))
    fi

    # 补丁 2: strip -g 不兼容 macOS
    # 用 perl 替换（sed 处理 ${} 转义有问题）
    for f in "$LIBCIMBAR_DIR/src/exe/"*/CMakeLists.txt; do
        if [ -f "$f" ]; then
            perl -i -pe 's/\$\{CMAKE_STRIP\} -g /\$\{CMAKE_STRIP\} /g' "$f"
        fi
    done
    ok "补丁 2 (strip -g) 已应用"
}

# ═══════════════════════════════════════════════════════════════
# 第 4 步：编译
# ═══════════════════════════════════════════════════════════════

build() {
    info "CMake 配置..."
    rm -rf "$BUILD_DIR"

    cmake -S "$LIBCIMBAR_DIR" -B "$BUILD_DIR" \
        -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DCPPFILESYSTEM="" \
        -Wno-dev

    info "编译 cimbar 解码器..."
    cmake --build "$BUILD_DIR" --target cimbar -j"$(nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 4)"

    info "编译 cimbar_extract..."
    cmake --build "$BUILD_DIR" --target cimbar_extract -j"$(nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 4)"

    ok "编译完成"
}

# ═══════════════════════════════════════════════════════════════
# 第 5 步：安装 cimbar 命令
# ═══════════════════════════════════════════════════════════════

install_cmd() {
    local src="$BUILD_DIR/build/src/exe/cimbar/cimbar"
    local extract_src="$BUILD_DIR/build/src/exe/cimbar_extract/cimbar_extract"

    if [ ! -f "$src" ]; then
        err "未找到编译产物: $src"
        exit 1
    fi

    mkdir -p "$INSTALL_DIR"

    # 创建包装脚本，而不是直接复制（这样路径变化时还能用）
    cat > "$INSTALL_DIR/cimbar" << WRAPPER
#!/usr/bin/env bash
exec "$src" "\$@"
WRAPPER
    chmod +x "$INSTALL_DIR/cimbar"

    cat > "$INSTALL_DIR/cimbar_extract" << WRAPPER
#!/usr/bin/env bash
exec "$extract_src" "\$@"
WRAPPER
    chmod +x "$INSTALL_DIR/cimbar_extract"

    ok "命令已安装到: $INSTALL_DIR/"
    echo ""
    echo "   将以下命令加入你的 shell 配置 (~/.zshrc / ~/.bashrc):"
    echo "   export PATH=\"\$PATH:$INSTALL_DIR\""
    echo ""
    echo "   或者直接运行下面这行（仅本次会话有效）:"
    echo "   export PATH=\"\$PATH:$INSTALL_DIR\""
}

# ═══════════════════════════════════════════════════════════════
# 主流程
# ═══════════════════════════════════════════════════════════════

echo ""
echo "╔══════════════════════════════════════════════════════╗"
echo "║            QRFile 一键构建                           ║"
echo "╚══════════════════════════════════════════════════════╝"
echo ""

detect_platform
fetch_libcimbar
apply_patches
build
install_cmd

echo ""
echo "╔══════════════════════════════════════════════════════╗"
echo "║  🎉 构建成功！                                      ║"
echo "╚══════════════════════════════════════════════════════╝"
echo ""
echo "   下一步："
echo "   1. 把 cimbar 加入 PATH:  export PATH=\"\$PATH:$INSTALL_DIR\""
echo "   2. 快速测试:            cimbar --help"
echo "   3. 编码文件:            cimbar --encode -i 文件 -o 输出前缀"
echo "   4. 解码文件:            cimbar 输出前缀*.png -o 输出目录"
echo ""

export PATH="$PATH:$INSTALL_DIR"
"$INSTALL_DIR/cimbar" -h 2>&1 | head -n 6
