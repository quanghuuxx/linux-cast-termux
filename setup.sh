#!/data/data/com.termux/files/usr/bin/bash
# Tải mã Termux:X11 đúng phiên bản và áp bản vá linux-cast
set -e
cd ~/linux-cast
[ -e ref/termux-x11 ] && { echo "ref/termux-x11 đã có, không làm gì."; exit 0; }
git clone https://github.com/termux/termux-x11.git ref/termux-x11
cd ref/termux-x11
git checkout -b linux-cast cd8b72d
git submodule update --init --depth 1 --jobs 8
git apply ~/linux-cast/patches/linux-cast.patch
