#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh run.sh --script examples/stage2.txt
