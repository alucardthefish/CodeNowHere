#!/usr/bin/env bash
set -euo pipefail

cmake -Brelease -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build release
