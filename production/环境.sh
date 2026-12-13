#!/bin/zsh
# 在作品目录运行，所有临时输出随工程保存在外置盘。
export TMPDIR="$PWD/production/cache/tmp"
export TEMP="$TMPDIR" TMP="$TMPDIR" MAGICK_TEMPORARY_PATH="$TMPDIR"
export XDG_CACHE_HOME="$PWD/production/cache" MPLCONFIGDIR="$PWD/production/cache/fonts"
export NUMBA_CACHE_DIR="$PWD/production/cache/build" CLANG_MODULE_CACHE_PATH="$PWD/production/cache/build"
export SWIFT_MODULECACHE_PATH="$CLANG_MODULE_CACHE_PATH" PYTHONDONTWRITEBYTECODE=1
mkdir -p "$TMPDIR" "$MPLCONFIGDIR" "$CLANG_MODULE_CACHE_PATH" production/cache/{encode,tests} production/checks releases
function activate_yanhuonao_python() {
    source "$(conda info --base)/etc/profile.d/conda.sh" && conda activate /Volumes/Fridish/env &&
    test "$CONDA_PREFIX" = /Volumes/Fridish/env && command -v python
}
