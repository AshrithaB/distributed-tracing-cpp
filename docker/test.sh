#!/bin/bash
# Run tests inside dev container

set -e

echo "Running tests inside dev container..."

docker-compose -f docker-compose.dev.yml run --rm dev-env bash -c "
  cd build && ctest -V --output-on-failure
"

echo "Tests complete!"
