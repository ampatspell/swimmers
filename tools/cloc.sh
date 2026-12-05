#!/bin/sh

# Counts the lines of the sketch, its code under src/ and its tools with cloc (from Homebrew), leaving out the
# generated sprite headers (src/sprites/generated). Arguments are passed on to cloc, e.g. --by-file.
#
# Usage: ./tools/cloc.sh [cloc options]
cd "$(dirname "$0")/.." || exit 1
cloc --exclude-dir=generated "$@" swimmers.ino src tools
