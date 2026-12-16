#!/bin/sh
# Fetch xiaozhi-esp32 at the commit this port is based on, fetch the ESPP4-A
# drivers, and add the board. Run once from this directory.
set -e
BASE=a78ca19d5bc9a12ee0853b9f509530276d36aa03
HERE="$(cd "$(dirname "$0")" && pwd)"
cd "$HERE"

if [ ! -d xiaozhi-esp32/.git ]; then
    git clone https://github.com/78/xiaozhi-esp32.git
fi
if [ ! -d ESPP4-A/.git ]; then
    git clone --depth 1 https://github.com/SmartArduino/ESPP4-A.git
fi

cd xiaozhi-esp32
git checkout -q "$BASE"
if git apply --check "$HERE/patches/xiaozhi-esp32-a78ca19.patch" 2>/dev/null; then
    git apply "$HERE/patches/xiaozhi-esp32-a78ca19.patch"
    echo "patch applied"
else
    echo "patch already applied or the tree was changed, skipping"
fi
mkdir -p main/boards/doit
rm -rf main/boards/doit/esp32-p4-devkit
cp -r "$HERE/board/doit/esp32-p4-devkit" main/boards/doit/

echo
echo "Ready. Activate ESP-IDF v6.1, then:"
echo "  cd xiaozhi-esp32 && python scripts/build.py doit/esp32-p4-devkit"
