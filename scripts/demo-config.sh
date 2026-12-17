#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh run.sh --vfs build/fixtures/files.zip --script examples/stage2.txt
