#!/bin/bash
set -eu
cd "$(dirname "$0")"
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
cmake -S . -B build/demo -DBUILD_TESTING=OFF
cmake --build build/demo --parallel
mkdir -p build/results
cd build/results
exec ../demo/src/ii03012_task_03
