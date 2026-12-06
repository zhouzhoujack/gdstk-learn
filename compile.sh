#!/usr/bin/env bash
#
# gdstk 一键编译脚本
#
#   默认行为：配置 CMake（Ninja）+ 构建 C++ 静态库 + 构建 Python 扩展 _gdstk，
#             并把 _gdstk*.so 复制到源码树 gdstk/ 目录下，实现原地 import。
#
# 用法：
#   ./compile.sh                 # 构建库 + Python 扩展（Debug）
#   ./compile.sh -t              # 构建后运行 pytest
#   ./compile.sh -j 8            # 8 路并行编译（也可 -j8 / --jobs=8）
#   ./compile.sh --release       # Release 构建
#   ./compile.sh -c              # 删除构建目录后重新编译
#   ./compile.sh --lib           # 只编译 C++ 静态库（不编译 Python 扩展）
#   ./compile.sh --python        # 只编译 Python 扩展
#   ./compile.sh --cpp-test      # 构建并运行 C++ 测试（ctest）
#   ./compile.sh --install       # 额外执行 cmake --install（装到 build/ 下）
#   ./compile.sh --wheel         # 构建 Python wheel（需要 scikit-build-core）
#
# 环境变量：GDSTK_JOBS（默认 4）、GDSTK_BUILD_DIR（默认 build/）、PYTHON（默认 python3）
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${GDSTK_BUILD_DIR:-${ROOT}/build}"
BUILD_TYPE="Debug"
JOBS="${GDSTK_JOBS:-4}"
PYTHON="${PYTHON:-python3}"

DO_CLEAN=0
DO_TEST=0
DO_CPP_TEST=0
DO_INSTALL=0
DO_WHEEL=0
# 默认两个目标都构建；显式给出 --lib / --python 时只构建指定目标
REQ_LIB=0
REQ_PY=0
DO_LIB=1
DO_PY=1

log() { printf '\033[1;34m==>\033[0m %s\n' "$*"; }
die() { printf '\033[1;31m[错误]\033[0m %s\n' "$*" >&2; exit 1; }

usage() {
    sed -n '3,21p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
    exit 0
}

# ---- 参数解析 ----------------------------------------------------------
while [[ $# -gt 0 ]]; do
    case "$1" in
        -h|--help)        usage ;;
        -t|--test)        DO_TEST=1 ;;
        --cpp-test)       DO_CPP_TEST=1 ;;
        -c|--clean)       DO_CLEAN=1 ;;
        -j|--jobs)        [[ $# -ge 2 ]] || die "$1 需要一个正整数参数"
                          JOBS="$2"; shift ;;
        -j*)              JOBS="${1#-j}" ;;
        --jobs=*)         JOBS="${1#*=}" ;;
        --debug)          BUILD_TYPE="Debug" ;;
        --release)        BUILD_TYPE="Release" ;;
        --build-type)     [[ $# -ge 2 ]] || die "$1 需要 Debug 或 Release"
                          BUILD_TYPE="$2"; shift ;;
        --lib)            REQ_LIB=1 ;;
        --python)         REQ_PY=1 ;;
        --install)        DO_INSTALL=1 ;;
        --wheel)          DO_WHEEL=1 ;;
        *)                die "未知参数：$1（用 -h 查看帮助）" ;;
    esac
    shift
done

if [[ $REQ_LIB -eq 1 || $REQ_PY -eq 1 ]]; then
    DO_LIB=$REQ_LIB
    DO_PY=$REQ_PY
fi

case "$BUILD_TYPE" in
    Debug|Release|RelWithDebInfo|MinSizeRel) ;;
    *) die "不支持的构建类型：$BUILD_TYPE（Debug/Release/RelWithDebInfo/MinSizeRel）" ;;
esac

[[ "$JOBS" =~ ^[1-9][0-9]*$ ]] || die "并行数必须是正整数：$JOBS"

command -v cmake >/dev/null || die "未找到 cmake"
command -v ninja >/dev/null || die "未找到 ninja"
command -v "$PYTHON" >/dev/null || die "未找到 Python 解释器：$PYTHON"

START_TIME=$SECONDS

# ---- wheel 模式：交给 PEP 517 构建 -------------------------------------
if [[ $DO_WHEEL -eq 1 ]]; then
    if ! "$PYTHON" -c "import scikit_build_core" >/dev/null 2>&1; then
        die "构建 wheel 需要 scikit-build-core，请先执行：$PYTHON -m pip install scikit-build-core"
    fi
    log "构建 wheel（$PYTHON -m build -w）"
    ( cd "$ROOT" && "$PYTHON" -m build -w )
    log "完成，产物位于 $ROOT/dist/"
    exit 0
fi

# ---- 清理 --------------------------------------------------------------
if [[ $DO_CLEAN -eq 1 ]]; then
    log "删除构建目录：$BUILD_DIR"
    rm -rf "$BUILD_DIR"
fi

# ---- 配置 --------------------------------------------------------------
log "配置 CMake（$BUILD_TYPE，Ninja，Python=$PYTHON）"
CMAKE_EXTRA_ARGS=()
if [[ $DO_CPP_TEST -eq 1 ]]; then
    CMAKE_EXTRA_ARGS+=(-DGDSTK_BUILD_CPP_TESTS=ON)
fi
cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DCMAKE_INSTALL_PREFIX="$BUILD_DIR" \
    -DSKBUILD=2 \
    -DSKBUILD_PROJECT_NAME=gdstk \
    -DPython_EXECUTABLE="$(command -v "$PYTHON")" \
    ${CMAKE_EXTRA_ARGS[@]+"${CMAKE_EXTRA_ARGS[@]}"}

# ---- 编译 --------------------------------------------------------------
TARGETS=()
if [[ $DO_LIB -eq 1 ]]; then TARGETS+=(gdstk); fi
if [[ $DO_PY  -eq 1 ]]; then TARGETS+=(_gdstk); fi
[[ ${#TARGETS[@]} -gt 0 ]] || die "没有要构建的目标"

log "编译目标：${TARGETS[*]}（-j${JOBS}）"
cmake --build "$BUILD_DIR" --target "${TARGETS[@]}" -j "$JOBS"

# ---- 把 Python 扩展放回源码树 -----------------------------------------
if [[ $DO_PY -eq 1 ]]; then
    shopt -s nullglob
    so_files=("$BUILD_DIR"/python/_gdstk*.so)
    shopt -u nullglob
    [[ ${#so_files[@]} -gt 0 ]] || die "未找到 _gdstk 共享库（$BUILD_DIR/python/）"

    log "复制 Python 扩展 -> gdstk/"
    rm -f "$ROOT"/gdstk/_gdstk*.so
    cp -f "${so_files[@]}" "$ROOT/gdstk/"

    ( cd "$ROOT" && "$PYTHON" -c "import gdstk; print('import gdstk OK:', gdstk.__version__)" ) \
        || die "导入 gdstk 失败"
fi

# ---- 安装（可选） ------------------------------------------------------
if [[ $DO_INSTALL -eq 1 ]]; then
    log "安装到 $BUILD_DIR"
    cmake --build "$BUILD_DIR" --target install -j "$JOBS"
fi

# ---- C++ 测试（可选） --------------------------------------------------
if [[ $DO_CPP_TEST -eq 1 ]]; then
    log "编译 C++ 测试并运行（ctest）"
    cmake --build "$BUILD_DIR" -j "$JOBS"
    ctest --test-dir "$BUILD_DIR" -R "_test$" --output-on-failure
fi

# ---- 测试（可选） ------------------------------------------------------
if [[ $DO_TEST -eq 1 ]]; then
    "$PYTHON" -m pytest --version >/dev/null 2>&1 \
        || die "未安装 pytest，请先执行：$PYTHON -m pip install pytest"
    log "运行测试：$PYTHON -m pytest tests -q"
    ( cd "$ROOT" && "$PYTHON" -m pytest tests -q )
fi

log "全部完成，耗时 $((SECONDS - START_TIME))s"
