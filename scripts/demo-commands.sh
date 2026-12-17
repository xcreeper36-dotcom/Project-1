#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh run.sh --vfs build/fixtures/nested.zip --script examples/stage4.txt
