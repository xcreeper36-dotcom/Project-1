#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh run.sh --vfs build/fixtures/minimal.zip --script examples/stage3.txt
