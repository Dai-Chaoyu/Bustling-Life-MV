#!/bin/zsh
set -euo pipefail
cd "$(dirname "$0")/../.."
source production/环境.sh
cache="$PWD/production/cache/animation"
mkdir -p "$cache"/{home,config,data}
export HOME="$cache/home" CFFIXED_USER_HOME="$cache/home"
export XDG_CONFIG_HOME="$cache/config" XDG_DATA_HOME="$cache/data"
/Applications/Godot.app/Contents/MacOS/Godot --headless --log-file "$cache/求解.log" \
    --path "$PWD/production/rigging" --script res://gait.gd -- "$cache"
