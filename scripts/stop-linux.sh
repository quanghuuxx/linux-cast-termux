#!/data/data/com.termux/files/usr/bin/bash

echo "Đang dừng giao diện và các dịch vụ nền..."
rm -f "$PREFIX/tmp/.linux-session"   # báo cho linux.sh biết đã dọn, khỏi dọn lần nữa
pkill -9 -f termux.x11
pkill -9 -f linux-cast/build/linux-cast   # không dùng -x: binder của Android đổi tên tiến trình
pkill -9 pulseaudio
su -c "rm -rf /data/data/com.termux/files/usr/tmp/.X*"

echo "Đang ngắt kết nối (unmount) các phân vùng Debian..."
if su -c '
DEBIAN_PATH="/data/local/tmp/chrootDebian"

# Gửi tín hiệu $1 tới mọi tiến trình có thư mục gốc (root) là chroot.
# Trả về 0 nếu còn tìm thấy tiến trình.
signal_chroot() {
    # Quét một lần bằng ls: nhanh hơn nhiều so với gọi readlink cho từng tiến trình
    pids=$(ls -ld /proc/[0-9]*/root 2>/dev/null | sed -n "s#.* /proc/\([0-9]*\)/root -> $DEBIAN_PATH\$#\1#p")
    [ -n "$pids" ] || return 1
    kill "$1" $pids 2>/dev/null
    return 0
}

# Cho app tối đa 5 giây để tự thoát (TERM), sau đó mới buộc dừng (KILL)
signal_chroot -TERM
i=0
while [ $i -lt 5 ] && signal_chroot -0; do sleep 1; i=$((i+1)); done
signal_chroot -KILL && sleep 1

# Umount an toàn: tách mount khỏi peer group (shared) TRƯỚC khi umount,
# để sự kiện umount KHÔNG lan ngược ra mount gốc của hệ thống (vd: /sdcard)
# => tránh việc gỡ nhầm làm máy mất bộ nhớ trong, phải reboot mới nhận lại.
umount_safe() {
    target="$1"
    # Bỏ qua nếu không phải là mountpoint (tránh umount nhầm)
    grep -q " $target " /proc/mounts || return 0
    # Cắt propagation: biến mount (và các mount con) thành private.
    # BẮT BUỘC dùng busybox: mount của toybox (/system/bin/mount) KHÔNG hỗ trợ --make-rprivate.
    # Nếu không tách được thì KHÔNG umount, để khỏi ảnh hưởng mount gốc.
    busybox mount --make-rprivate "$target" 2>/dev/null || return 1
    # Umount thường trước, chỉ lazy khi thật sự còn bận
    umount "$target" 2>/dev/null || umount -l "$target" 2>/dev/null
}

# Thứ tự: mount con trước, mount cha sau.
# Lặp lại để gỡ hết các lớp mount bị chồng.
i=0
while [ $i -lt 10 ] && grep -q " $DEBIAN_PATH/" /proc/mounts; do
    for m in tmp sdcard sys proc dev/pts dev; do
        umount_safe "$DEBIAN_PATH/$m"
    done
    i=$((i+1))
done

if grep " $DEBIAN_PATH/" /proc/mounts; then exit 1; fi
exit 0
'; then
    echo "Đã tắt hoàn toàn Debian Linux an toàn!"
else
    echo "[Cảnh báo] Chưa gỡ được hết mount (xem danh sách ở trên). ĐỪNG xoá thư mục chroot, hãy khởi động lại máy."
    exit 1
fi
