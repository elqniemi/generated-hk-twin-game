#!/usr/bin/env bash
set -euo pipefail
# Runtime and native build dependencies for Ubuntu and Debian.
if [[ $(id -u) -eq 0 ]]; then
    command_prefix=()
else
    command_prefix=(sudo)
fi
"${command_prefix[@]}" apt-get update
"${command_prefix[@]}" apt-get install -y cmake ninja-build g++ libgl1-mesa-dev libglew-dev libglfw3-dev libglm-dev libsdl2-dev
