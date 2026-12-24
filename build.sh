#!/data/data/com.termux/files/usr/bin/bash
# Build linux-cast; file chạy chỉ dùng thư viện hệ thống Android
cd ~/linux-cast; rm -f build/linux-cast; ninja -C build linux-cast > build.log 2>&1 || { grep -E 'error|undefined' build.log | head -20; exit 1; }
python3 -I fixrpath.py build/linux-cast && echo built
