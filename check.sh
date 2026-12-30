#!/usr/bin/env bash
# Run this before every commit: builds, tests and lints Helium.
set -euo pipefail
cd "$(dirname "$0")"

# Wait for dev.sh if it's building, so they don't build over each other.
mkdir -p build
exec 8>build/.build.lock
flock 8

cmake --preset debug >/dev/null
cmake --build --preset debug
ctest --preset debug
find src -name '*.cpp' -print0 | xargs -0 -n1 -P4 clang-tidy --quiet --warnings-as-errors='*' -p build
shellcheck check.sh dev.sh tests/*.sh

echo
echo "All good. Ready to commit."
