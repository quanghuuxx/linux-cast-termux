# linux-cast (phía Termux)

Đưa desktop Linux từ điện thoại Android sang Mac qua cáp USB. Một chương trình gồm máy chủ X (từ Termux:X11), GPU vẽ thẳng vào bộ nén HEVC phần cứng, gửi video và nhận chuột, phím. Không cần app Termux:X11.

Đã thử trên Mi 9T Pro (Adreno 640), Android 16: 1080p, khoảng 60 fps. Máy khác chưa thử.

## Cài trong Termux
```
curl -fsSL https://raw.githubusercontent.com/quanghuuxx/linux-cast-termux/master/install.sh | bash
```
Cần máy 64-bit, Android 11 trở lên và khoảng 1,5 GB trống. Chạy lại lệnh này để cập nhật. Không cần root để cài.

Mã nằm ở `~/linux-cast`, các script dùng đúng đường dẫn này. Tự build lại: `bash ~/linux-cast/build.sh`.

## Chạy
```
linux-cast
```
Không có tham số thì chạy ở màn hình `:0`, tương đương `linux-cast -- :0 -ac -noreset`.
Trên Mac: `adb forward tcp:0 localabstract:linux-cast`, rồi nối app vào cổng được in ra. Giao thức nằm ở `docs/macos-plan.md`, mục 5.

`linux-cast` chỉ tạo ra màn hình trống, chạy như nhau trên máy có root và không root. Muốn thấy desktop thì mở Linux trỏ vào màn hình đó, theo một trong các cách dưới đây.

## Mở desktop: máy không root
Mở hai phiên Termux. **Phiên 1** chạy `linux-cast` và để nguyên. **Phiên 2** mở desktop theo cách A hoặc B.

Hai cách này viết theo tài liệu của Termux và proot-distro 5.12, **chưa chạy thử với linux-cast**.

### Cách A: XFCE ngay trong Termux
Nhẹ và đơn giản nhất. Chỉ cài được ứng dụng có trong kho Termux.
```
# cài một lần
pkg install x11-repo
pkg install xfce4 dbus

# mỗi lần chạy
DISPLAY=:0 dbus-launch --exit-with-session startxfce4
```

### Cách B: Debian qua proot
Có đủ kho ứng dụng của Debian, nhưng chậm hơn chroot.
```
# cài một lần
pkg install proot-distro
proot-distro install debian:trixie
proot-distro login debian -- sh -c "apt update && apt install -y xfce4 dbus-x11 && adduser --gecos '' linux"

# mỗi lần chạy
proot-distro login debian --user linux --shared-tmp -- env DISPLAY=:0 dbus-launch --exit-with-session startxfce4
```
Bắt buộc có `--shared-tmp`, để Debian thấy được máy chủ X.

**Tắt:** đăng xuất XFCE, rồi bấm Ctrl+C ở phiên 1.

Android 12 trở lên có thể tự tắt tiến trình nền của Termux. Nếu desktop hay bị văng, tắt giới hạn tiến trình con trong Tuỳ chọn nhà phát triển (tên mục tuỳ máy và bản Android).

## Mở desktop: máy có root (chroot)
Nhanh nhất, và là cách đã chạy thật. Script tự bật `linux-cast`, âm thanh, gắn thư mục, mở XFCE và dọn sạch khi tắt, nên chỉ cần một phiên Termux.

Cần có sẵn:
- Termux được cấp quyền root (APatch, Magisk hoặc KernelSU), và gọi được `busybox` trong `su`.
- Debian đã giải nén ở `/data/local/tmp/chrootDebian`, trong đó có `xfce4`, `dbus-x11` và một người dùng thường trong `/home`. Nếu để chỗ khác, sửa `DEBIAN_PATH` trong **cả hai** script.

```
# cài một lần
pkg install pulseaudio
mkdir -p ~/.termux
cp -i ~/linux-cast/scripts/linux.sh ~/linux-cast/scripts/stop-linux.sh ~/.termux/
ln -s ~/.termux/linux.sh ~/linux
ln -s ~/.termux/stop-linux.sh ~/stop-linux
```
Mở `~/.termux/linux.sh`, đổi `TEN-WIFI-CUA-BAN` thành tên Wi-Fi của bạn. Với mạng khác, script sẽ hỏi lại trước khi chạy.

```
~/linux        # mở desktop
~/linux cpu    # ghép cửa sổ bằng CPU, dùng khi GPU bị lỗi
~/stop-linux   # tắt, hoặc đăng xuất XFCE
```
**Đừng xoá thư mục Debian khi desktop đang chạy**: bộ nhớ trong của máy đang được gắn vào đó. Luôn chạy `~/stop-linux` trước, và chỉ xoá khi nó báo đã tắt hoàn toàn.

## GPU cho ứng dụng Linux
Việc vẽ màn hình và nén video luôn dùng GPU và chip nén. Riêng ứng dụng Linux muốn vẽ bằng GPU thì cần driver Turnip, chỉ dành cho chip Adreno (Snapdragon) và không cần root. Kho này không kèm Turnip; thiếu nó thì ứng dụng vẽ bằng CPU.

Khung hình của ứng dụng dùng Turnip được GPU đọc thẳng, CPU không phải chép. linux-cast tự kiểm tra driver, máy nào không hỗ trợ thì tự quay về cách chép bằng CPU. Nếu hình bị lỗi, thử tắt phần này bằng `CAST_DIRECT=0 linux-cast`.

## Kích thước hình truyền đi
Mặc định **1920x1080 (tỉ lệ 16:9), 60 fps, 20 Mbps**. Kích thước này độc lập với màn hình điện thoại.

App trên Mac quyết định kích thước: khi kết nối, app gửi chiều rộng, chiều cao, fps và bitrate mong muốn, desktop Linux đổi theo đúng cỡ đó. Hình được truyền 1:1, không co giãn trên điện thoại; app Mac tự co theo cửa sổ.

| Thông số | Giới hạn | Ghi chú |
|---|---|---|
| Chiều rộng | 640–3840 | làm tròn xuống bội số của 8 |
| Chiều cao | 480–2160 | làm tròn xuống số chẵn |
| Tỉ lệ | tuỳ ý | không bắt buộc 16:9, ví dụ 1920x1200 là 16:10 |
| Fps | 10–60 | màn hình đứng yên thì không gửi khung nào |
| Bitrate | 1–80 Mbps | CBR; trang web thường chỉ dùng vài Mbps |

Giá trị ngoài giới hạn được đưa về mức gần nhất, và điện thoại báo lại kích thước thật trong gói HELLO_ACK. Riêng 1360x768 được đổi thành 1352x768.

Đã thử: 1280x720, 1352x768, 1600x900, 1920x1080, 2560x1440. Riêng 1920x1200 mới thử tạo video với màn hình trống. Các cỡ khác, gồm cả 4K, chưa thử.

Đặt cỡ desktop trước khi Mac kết nối (sau đó dùng theo yêu cầu của app):
```
linux-cast -s 2560x1440 -r 60 -- :0 -ac -noreset
```

## Kiểm tra
- `bash phone/nettest.sh`: kết nối, chuột, phím, ngắt giữa chừng.
- `bash phone/abtest.sh TÊN "khoá=số,..."`: so màu video với ảnh gốc.

Cần `pkg install libx11 libxcb` và biên dịch các file `.c` trong `phone/`:
```
cd ~/linux-cast/phone
clang -O2 -w -o anim anim.c -lxcb
clang -O2 -w -o hover hover.c -lxcb -lm
clang -O2 -w -o evlog evlog.c -lX11
for f in dec cdiff; do clang --target=aarch64-linux-android30 -O2 -w -o $f $f.c -L/system/lib64 -lmediandk -ldl -lm -Wl,--allow-shlib-undefined; done
```

## Giấy phép
GPLv3, vì dựa trên [Termux:X11](https://github.com/termux/termux-x11).
