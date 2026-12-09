#!/bin/bash
# Assemble dist/eternaldominion.zip (PortMaster layout). Requires `make arm64` first.
set -e
cd "$(dirname "$0")/.."
[ -f build-arm64/eternaldominion ] || { echo "run: make arm64"; exit 1; }
OUT=dist/pkg; rm -rf dist; mkdir -p $OUT/eternaldominion/libs $OUT/eternaldominion/save
cp portmaster/EternalDominion.sh $OUT/; cp portmaster/port.json $OUT/eternaldominion/; cp portmaster/eternaldominion/README.md $OUT/eternaldominion/
cp build-arm64/eternaldominion $OUT/eternaldominion/; aarch64-linux-gnu-strip $OUT/eternaldominion/eternaldominion
cp README.md $OUT/eternaldominion/README_PROJECT.md; cp -r data assets $OUT/eternaldominion/; cp docs/*.md $OUT/eternaldominion/ 2>/dev/null || true; find $OUT/eternaldominion/data/art/ai -name "raw_*" -delete; rm -rf $OUT/eternaldominion/data/art/heroes $OUT/eternaldominion/data/art/enemies
cp LICENSE* $OUT/eternaldominion/ 2>/dev/null || true
touch $OUT/eternaldominion/save/.keep
(cd $OUT && zip -qr ../eternaldominion.zip .); ls -la dist/eternaldominion.zip
