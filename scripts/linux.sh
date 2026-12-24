#!/data/data/com.termux/files/usr/bin/bash
# Cách dùng: ~/linux       ghép cửa sổ desktop bằng GPU (Turnip)
#            ~/linux cpu   chạy desktop bằng CPU, dùng khi GPU bị lỗi
#            ~/linux pc    GPU, hiện trên máy tính qua cáp USB (scrcpy), không mở trên điện thoại
#            ~/linux mac   GPU, gửi thẳng sang app LinuxCast trên Mac qua cáp USB, không cần Termux:X11
ON_PC=0
ON_MAC=0
LINUX_CAST="$HOME/linux-cast/build/linux-cast"
case "${1:-gpu}" in
    gpu) DESKTOP_GPU=1 ;;
    cpu) DESKTOP_GPU=0 ;;
    pc)  DESKTOP_GPU=1; ON_PC=1 ;;
    mac) DESKTOP_GPU=1; ON_MAC=1 ;;
    *) echo "Cách dùng: $0 [gpu|cpu|pc|mac]"; exit 2 ;;
esac

if [ "$ON_MAC" = 1 ] && [ ! -x "$LINUX_CAST" ]; then
    echo "Thiếu $LINUX_CAST. Chạy: bash ~/linux-cast/build.sh"
    exit 1
fi

# 0. Kiểm tra kết nối mạng: chỉ chạy nếu đang dùng 4G hoặc WiFi "TEN-WIFI-CUA-BAN"
ALLOWED_SSID="TEN-WIFI-CUA-BAN"
NET_OK=0
IFACE=$(su -c "ip route get 1.1.1.1 2>/dev/null" 2>/dev/null | grep -oE 'dev [^ ]+' | awk '{print $2}' | head -n1)
case "$IFACE" in
    rmnet*|ccmni*|ccinet*|v4-rmnet*)
        echo "[Mạng] Đang dùng dữ liệu di động (4G) qua interface: $IFACE"
        NET_OK=1
        ;;
    wlan*)
        CUR_SSID=$(su -c "dumpsys wifi | grep -m1 'mWifiInfo'" 2>/dev/null | sed -E 's/.*[^B]SSID: "([^"]*)".*/\1/')
        echo "[Mạng] Đang kết nối WiFi: '$CUR_SSID'"
        [ "$CUR_SSID" = "$ALLOWED_SSID" ] && NET_OK=1
        ;;
    *)
        echo "[Mạng] Không phát hiện kết nối internet (interface: '${IFACE:-none}')"
        ;;
esac

if [ "$NET_OK" -ne 1 ]; then
    printf "[Cảnh báo] Mạng hiện tại không phải 4G hoặc WiFi '%s'. Vẫn khởi động Linux? (y/N) " "$ALLOWED_SSID"
    read -r ANSWER
    case "$ANSWER" in
        y|Y|yes|YES) echo "Tiếp tục..." ;;
        *) echo "Đã huỷ khởi động."; exit 1 ;;
    esac
fi

# Đánh dấu phiên này, để khi kết thúc chỉ tự dọn đúng phiên của mình
RUN_FILE="$PREFIX/tmp/.linux-session"
echo $$ > "$RUN_FILE"
trap : INT   # Ctrl+C: dừng desktop nhưng vẫn chạy tiếp phần tự dọn ở cuối

# 1. Dọn dẹp tiến trình và socket cũ bị kẹt
pkill -9 -f termux.x11
pkill -9 -f linux-cast/build/linux-cast   # không dùng -x: binder của Android đổi tên tiến trình
su -c "rm -rf /data/data/com.termux/files/usr/tmp/.X*"

# 2. Khởi động âm thanh và Termux-X11 (GPU: dùng lệnh turnip trong Debian)
pulseaudio --start --load="module-native-protocol-tcp auth-ip-acl=127.0.0.1 auth-anonymous=1" --exit-idle-time=-1
if [ "$ON_MAC" = 1 ]; then
    "$LINUX_CAST" -- :0 -ac -noreset > "$PREFIX/tmp/linux-cast.log" 2>&1 &
    CAST_PID=$!
else
    termux-x11 :0 &
fi
sleep 3
if [ "$ON_MAC" = 1 ] && ! kill -0 "$CAST_PID" 2>/dev/null; then
    echo "linux-cast không khởi động được:"
    tail -n 5 "$PREFIX/tmp/linux-cast.log"
    bash "$HOME/.termux/stop-linux.sh"
    exit 1
fi

# Cấp quyền thư mục /tmp
chmod 1777 $PREFIX/tmp

# Mở cửa sổ Termux-X11 lên màn hình (chế độ pc và mac: hình hiện trên máy tính)
if [ "$ON_MAC" = 1 ]; then
    echo "[Mac] Cắm cáp USB rồi mở app LinuxCast trên Mac. Nhật ký: $PREFIX/tmp/linux-cast.log"
elif [ "$ON_PC" = 1 ]; then
    echo "[PC] Cắm cáp USB rồi chạy trên máy tính:"
    echo "  scrcpy --new-display=1920x1080/160 --start-app=com.termux.x11 --keyboard=uhid"
else
    am start --user 0 -n com.termux.x11/.MainActivity
fi

# 3. Mount phân vùng và khởi chạy Debian XFCE
su -c '
DEBIAN_PATH="/data/local/tmp/chrootDebian"
trap : INT   # Ctrl+C chỉ dừng desktop, phần dọn dẹp bên dưới vẫn chạy

mount -o remount,dev,suid /data
# Chỉ mount nếu chưa mount, tránh chồng mount khi chạy script nhiều lần
bind_once() {
    grep -q " $2 " /proc/mounts && return 0
    mount --bind "$1" "$2"
}
bind_once /dev $DEBIAN_PATH/dev
bind_once /dev/pts $DEBIAN_PATH/dev/pts
bind_once /proc $DEBIAN_PATH/proc
bind_once /sys $DEBIAN_PATH/sys
bind_once /sdcard $DEBIAN_PATH/sdcard
bind_once /data/data/com.termux/files/usr/tmp $DEBIAN_PATH/tmp

# Tách propagation (shared -> slave) ngay sau khi bind: chroot vẫn nhận cập nhật
# từ hệ thống, nhưng khi unmount lúc tắt sẽ KHÔNG lan ngược làm mất bộ nhớ trong.
# BẮT BUỘC dùng busybox: mount của toybox KHÔNG hỗ trợ --make-rslave.
for m in dev dev/pts proc sys sdcard tmp; do
    busybox mount --make-rslave "$DEBIAN_PATH/$m" 2>/dev/null
done

USER_NAME=$(ls $DEBIAN_PATH/home | head -n 1)

chroot $DEBIAN_PATH /bin/su - $USER_NAME -c "DISPLAY=:0 PULSE_SERVER=127.0.0.1 DESKTOP_GPU='"$DESKTOP_GPU"' dbus-launch --exit-with-session startxfce4"

# >>> dọn tiến trình sót
# XFCE đã thoát, nhưng app còn sót (Brave, dbus...) vẫn giữ terminal làm su không
# kết thúc. Dừng chúng tại đây, chỉ khi đây vẫn là phiên hiện tại.
if [ "$(cat /data/data/com.termux/files/usr/tmp/.linux-session 2>/dev/null)" = "'"$$"'" ]; then
    signal_chroot() {
        # Quét một lần bằng ls: nhanh hơn nhiều so với gọi readlink cho từng tiến trình
        pids=$(ls -ld /proc/[0-9]*/root 2>/dev/null | sed -n "s#.* /proc/\([0-9]*\)/root -> $DEBIAN_PATH\$#\1#p")
        [ -n "$pids" ] || return 1
        kill "$1" $pids 2>/dev/null
        return 0
    }
    signal_chroot -TERM
    i=0
    while [ $i -lt 5 ] && signal_chroot -0; do sleep 1; i=$((i+1)); done
    signal_chroot -KILL
fi
# <<< dọn tiến trình sót
'

# 4. Desktop đã kết thúc (đăng xuất hoặc Ctrl+C): tự dọn dẹp.
# Bỏ qua nếu stop-linux đã được chạy tay hoặc một phiên ~/linux mới đã mở.
if [ "$(cat "$RUN_FILE" 2>/dev/null)" = "$$" ]; then
    bash "$HOME/.termux/stop-linux.sh"
    # Phải gọi qua root: Android chặn Termux tự mở lại cửa sổ khi đang chạy nền
    su -c "am start --user 0 -n com.termux/.app.TermuxActivity" >/dev/null 2>&1
fi
