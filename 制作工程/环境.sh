#!/bin/zsh
# 在作品目录运行，所有临时输出随工程保存在外置盘。
export TMPDIR="$PWD/制作工程/缓存/临时"
export TEMP="$TMPDIR" TMP="$TMPDIR" MAGICK_TEMPORARY_PATH="$TMPDIR"
export XDG_CACHE_HOME="$PWD/制作工程/缓存" MPLCONFIGDIR="$PWD/制作工程/缓存/字体"
export NUMBA_CACHE_DIR="$PWD/制作工程/缓存/编译" CLANG_MODULE_CACHE_PATH="$PWD/制作工程/缓存/编译"
export SWIFT_MODULECACHE_PATH="$CLANG_MODULE_CACHE_PATH" PYTHONDONTWRITEBYTECODE=1
mkdir -p "$TMPDIR" "$MPLCONFIGDIR" "$CLANG_MODULE_CACHE_PATH" 制作工程/缓存/{编码,测试} 制作工程/检查 成片
function activate_yanhuonao_python() {
    source "$(conda info --base)/etc/profile.d/conda.sh" && conda activate /Volumes/Fridish/env &&
    test "$CONDA_PREFIX" = /Volumes/Fridish/env && command -v python
}
