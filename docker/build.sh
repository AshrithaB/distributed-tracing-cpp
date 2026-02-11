#!/bin/bash
# Build C++ code inside dev container

set -e

echo "Building C++ code inside dev container..."

docker-compose -f docker-compose.dev.yml run --rm dev-env bash -c "
  mkdir -p build && cd build
  cmake .. -DCMAKE_BUILD_TYPE=Debug
  cmake --build . -j\$(nproc)
"

echo "Build complete!"
