#!/data/data/com.termux/files/usr/bin/bash
# Cài hoặc cập nhật linux-cast trong Termux:
#   curl -fsSL https://raw.githubusercontent.com/quanghuuxx/linux-cast-termux/master/install.sh | bash
# Mọi thứ nằm trong hàm, để tải dở dang thì không chạy nửa chừng.
set -euo pipefail

die() { echo "[Lỗi] $*" >&2; exit 1; }
step() { printf '\n==> %s\n' "$*"; }

main() {
    local repo="${LINUX_CAST_REPO:-https://github.com/quanghuuxx/linux-cast-termux.git}" dir="$HOME/linux-cast"

    case "${PREFIX:-}" in */com.termux/files/usr) ;; *) die "Chỉ chạy được trong Termux." ;; esac
    [ "$(id -u)" != 0 ] || die "Đừng chạy bằng root, hãy chạy bằng người dùng Termux bình thường."
    [ "$(uname -m)" = aarch64 ] || die "Cần máy 64-bit (aarch64), máy này là $(uname -m)."
    [ "$(getprop ro.build.version.sdk)" -ge 30 ] || die "Cần Android 11 trở lên."
    [ "$(df -Pk "$HOME" | awk 'NR==2 {print $4}')" -gt 1500000 ] || die "Cần trống ít nhất 1,5 GB."

    step "1/4 Cài các gói cần thiết"
    export DEBIAN_FRONTEND=noninteractive
    # </dev/null: khi chạy bằng curl | bash, stdin là chính script này
    pkg install -y x11-repo </dev/null
    pkg install -y git clang cmake ninja python bison patch zlib ndk-sysroot libandroid-shmem xkeyboard-config </dev/null

    step "2/4 Tải linux-cast"
    if [ -d "$dir/.git" ]; then
        git -C "$dir" pull --ff-only </dev/null || die "Không cập nhật được $dir (có sửa đổi riêng?)."
    elif [ -e "$dir" ]; then
        die "$dir đã tồn tại nhưng không phải kho linux-cast. Đổi tên thư mục đó rồi chạy lại."
    else
        git clone "$repo" "$dir" </dev/null
    fi

    step "3/4 Tải mã Termux:X11 và build (vài phút)"
    bash "$dir/setup.sh" </dev/null
    bash "$dir/configure.sh" </dev/null >"$dir/configure.log" 2>&1 || { tail -n 20 "$dir/configure.log"; die "Cấu hình thất bại, xem $dir/configure.log"; }
    bash "$dir/build.sh" </dev/null || die "Build thất bại, xem $dir/build.log"

    step "4/4 Kiểm tra bộ nén của máy"
    local out="$dir/selftest.h265"
    timeout -s KILL 10 "$dir/build/linux-cast" -t 3 -o "$out" -- :97 -ac -noreset >"$dir/selftest.log" 2>&1 </dev/null || true
    if [ -s "$out" ]; then
        echo "Bộ nén chạy được."
    else
        tail -n 5 "$dir/selftest.log"
        echo "[Cảnh báo] Đã build xong nhưng máy này không tạo được video, xem $dir/selftest.log"
    fi
    rm -f "$out"

    cat >"$PREFIX/bin/linux-cast" <<'WRAP'
#!/data/data/com.termux/files/usr/bin/sh
# Không có tham số: mở màn hình :0
[ $# -gt 0 ] || set -- -- :0 -ac -noreset
exec "$HOME/linux-cast/build/linux-cast" "$@"
WRAP
    chmod 755 "$PREFIX/bin/linux-cast"

    cat <<'DONE'

Đã cài xong.
  linux-cast                      chạy máy chủ ở màn hình :0
  export DISPLAY=:0               rồi mở ứng dụng X trong một phiên Termux khác
  Trên Mac: cắm cáp USB, bật gỡ lỗi USB, mở app LinuxCast
Mở cả desktop trong chroot: xem ~/linux-cast/scripts/linux.sh
DONE
}

main "$@"
