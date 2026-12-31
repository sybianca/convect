#!/usr/bin/env bash
# SPDX-License-Identifier: AGPL-3.0-only
# Every test of the engine. No submodules, no JUCE.
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -S . -B build/quick -G Ninja -DCMAKE_BUILD_TYPE=Release -DCONVECT_BUILD_PLUGIN=OFF
cmake --build build/quick --parallel 4
ctest --test-dir build/quick --parallel 4 --output-on-failure --no-tests=error
