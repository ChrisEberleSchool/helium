#!/usr/bin/env bash
# Rebuilds and runs Helium every time you save. Leave it running.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build

# One round: build, then run. The lock stops check.sh building at the same time.
if [[ ${1:-} == --once ]]; then
    [[ -f build/build.ninja ]] || flock build/.build.lock cmake --preset debug
    flock build/.build.lock cmake --build --preset debug
    exec ./build/helium
fi

# Two watchers would build over each other, so only allow one.
exec 9>build/.dev.lock
if ! flock -n 9; then
    echo "dev.sh is already running in another terminal. To stop it: pkill watchexec"
    exit 1
fi

# --restart: a save during a build starts again, instead of being ignored
watchexec --restart -w src -W . -e cpp,hpp,txt -- ./dev.sh --once &

# Stop the watcher when you press Ctrl+C or close the terminal.
trap 'kill $! 2>/dev/null; wait' EXIT
trap exit INT TERM HUP
wait
