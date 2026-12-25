# linux-cast (phía Termux)

Đưa desktop Linux (chroot) từ điện thoại Android sang Mac qua cáp USB. Một chương trình gồm máy chủ X (từ Termux:X11), GPU vẽ thẳng vào bộ nén HEVC phần cứng, gửi video và nhận chuột, phím. Không cần app Termux:X11.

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

`scripts/linux.sh` là ví dụ mở cả desktop XFCE (cần đặt cả hai file trong `scripts/` vào `~/.termux/`). Nó cần root, chroot Debian ở `/data/local/tmp/chrootDebian` và Turnip; sửa `ALLOWED_SSID` cho hợp với bạn.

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
