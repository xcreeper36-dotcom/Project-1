#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
for name in minimal files nested; do
    sh run.sh --vfs "build/fixtures/$name.zip" --script examples/stage3.txt
done
