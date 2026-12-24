# linux-cast: kế hoạch làm app macOS

Tài liệu này dành cho agent viết code trên macOS. Nó tự đủ thông tin, không cần xem code phía điện thoại.

## 1. Mục tiêu
- App macOS hiện desktop Linux đang chạy trên điện thoại Android qua cáp USB, điều khiển được bằng chuột và bàn phím của Mac.
- Ưu tiên số 1 là độ trễ thấp. Không dùng scrcpy, ffmpeg hay thư viện ngoài trong app; chỉ cần `adb`.
- Đường đi: máy chủ X trên điện thoại → GPU → chip nén H.265 → USB (`adb forward`) → app này giải mã bằng VideoToolbox → Metal.

## 2. Hiện trạng
- Điện thoại đã tạo được luồng H.265 đúng hình, 1920x1080, tối đa khoảng 58 fps; vẽ và nén trung bình 16–19 ms, đỉnh gần 50 ms.
- Điện thoại **chưa có** phần gửi qua USB và nhận chuột, phím. Phần đó sẽ được viết riêng theo đúng giao thức ở mục 5.
- Vì vậy hãy phát triển và kiểm thử bằng máy chủ giả lập (mục 9). Không tự đổi giao thức; nếu thấy cần đổi, ghi đề xuất vào `PROTOCOL-NOTES.md`.

## 3. Công nghệ
- Swift, AppKit, macOS 13 trở lên, chạy được trên Apple Silicon và Intel.
- Swift Package, build bằng `swift build -c release`, kèm script `make-app.sh` đóng gói `LinuxCast.app` (ký ad-hoc). Chỉ cần Xcode Command Line Tools: biên dịch shader Metal lúc chạy từ chuỗi nguồn, vì CLT có thể không có trình biên dịch `metal`.
- Không bật App Sandbox, vì app phải chạy `adb`.
- Viết mới hoàn toàn, không chép mã từ Termux:X11 (GPLv3).

## 4. Kết nối
- App mở từ Finder không có PATH của shell. Tìm `adb` theo thứ tự: đường dẫn người dùng đã lưu, `/opt/homebrew/bin/adb`, `/usr/local/bin/adb`, `~/Library/Android/sdk/platform-tools/adb`. Không thấy thì hiện hướng dẫn cài.
- Chạy `adb devices -l`, chọn máy ở trạng thái `device` nối qua USB. Nhiều máy thì cho chọn. `unauthorized` thì nhắc bấm cho phép trên điện thoại.
- Chạy `adb -s SERIAL forward tcp:0 localabstract:linux-cast`; lệnh in ra cổng được cấp. Kết nối tới `127.0.0.1:CỔNG`, bật `TCP_NODELAY`. Khi thoát, chỉ gỡ đúng cổng đó bằng `adb -s SERIAL forward --remove tcp:CỔNG`.
- `adb` nhận kết nối TCP kể cả khi điện thoại chưa chạy máy chủ, rồi mới đóng lại. Chỉ coi là đã kết nối khi nhận được HELLO_ACK; quá 3 giây thì đóng và thử lại.
- Mất kết nối: giữ khung hình cuối, hiện "Đang kết nối lại", thử lại sau 0,5 / 1 / 2 giây, sau đó cứ 2 giây một lần. Tạo lại `forward` nếu cáp vừa được cắm lại.

## 5. Giao thức phiên bản 1
Một kết nối TCP hai chiều. Mọi số nguyên và số thực đều **little-endian**, các trường xếp liền nhau, không đệm.

Đầu mỗi gói dài 8 byte: `type` u8, `flags` u8, `reserved` u16 = 0, `length` u32 (số byte dữ liệu theo sau). Tối đa 16 MiB, lớn hơn thì ngắt kết nối. Gặp `type` lạ thì đọc bỏ đủ `length` byte rồi đi tiếp.

**Mac → điện thoại**
- `0x81` HELLO, gửi đầu tiên: magic 4 byte ASCII `LCST`, version u16 = 1, width u16, height u16, fps u16, bitrate u32 (bit/giây), caps u32 (bit 0: Mac tự vẽ con trỏ; bit 1: clipboard).
- `0x82` MOUSE_MOVE: x f32, y f32, tính theo pixel của màn hình Linux, gốc ở góc trên bên trái.
- `0x83` MOUSE_BUTTON: button u8 (1 trái, 2 giữa, 3 phải), down u8 (1 nhấn, 0 nhả).
- `0x84` SCROLL: dx f32, dy f32; 120 là một nấc chuột; dương là cuộn sang phải và xuống dưới.
- `0x85` KEY: code u16 (mã evdev của Linux, **không** cộng 8), down u8.
- `0x86` TEXT: chuỗi UTF-8, để nhập ký tự không có phím tương ứng.
- `0x87` RELEASE_ALL: không có dữ liệu; điện thoại nhả mọi phím và nút chuột.
- `0x88` REQUEST_KEYFRAME: không có dữ liệu.
- `0x89` CLIPBOARD: chuỗi UTF-8, tối đa 1 MiB.
- `0x8A` PING: token u64.

**Điện thoại → Mac**
- `0x01` HELLO_ACK: version u16, width u16, height u16, fps u16, codec u8 (1 = HEVC), 3 byte 0, caps u32 (những tính năng được chấp nhận). Dùng width và height này, không dùng số đã xin.
- `0x02` VIDEO_CONFIG: VPS, SPS, PPS dạng Annex B. Có thể đến lại nhiều lần; chỉ tạo lại bộ giải mã khi nội dung đổi.
- `0x03` VIDEO_FRAME: flags bit 0 = khung khóa; pts_us u64 (đồng hồ của điện thoại), seq u32, rồi **một khung hoàn chỉnh** dạng Annex B.
- `0x04` CURSOR_SHAPE (chỉ khi caps bit 0): width u16, height u16, hotX u16, hotY u16, rồi điểm ảnh BGRA nhân sẵn alpha. Rộng và cao bằng 0 là ẩn con trỏ.
- `0x05` CLIPBOARD: chuỗi UTF-8.
- `0x06` PONG: trả lại token u64.

## 6. Video: các điểm dễ sai
- **Mỗi khung có 2 lát (slice NAL).** Gom tất cả lát của khung vào cùng một `CMSampleBuffer`. Coi mỗi lát là một khung sẽ hỏng hình.
- Mã bắt đầu trong luồng thật là `00 00 00 01`; bộ tách nên nhận cả `00 00 01`. Đổi mỗi NAL sang dạng độ dài 4 byte **big-endian** mà VideoToolbox yêu cầu.
- Tạo mô tả định dạng bằng `CMVideoFormatDescriptionCreateFromHEVCParameterSets`. Không đưa VPS, SPS, PPS vào dữ liệu khung.
- **Màu là BT.601, dải hẹp (16–235)**, suy ra từ màu đo được trên khung mẫu. Đừng để macOS mặc định sang BT.709: màu đỏ thuần sẽ thành khoảng (255, 25, 0). Tự đổi YUV sang RGB trong shader với ma trận BT.601.
- Không có B-frame. Giải mã theo thứ tự nhận, hiện ngay, không đệm theo `pts`.
- Dùng `VTDecompressionSession`, bật `RealTime`, yêu cầu giải mã bằng phần cứng, đầu ra NV12 dải hẹp, tương thích Metal.
- **Không bỏ khung trước khi giải mã**, vì khung sau cần khung trước. Chỉ được bỏ khung đã giải mã khi có khung mới hơn.
- Màn hình Linux đứng yên thì điện thoại không gửi khung nào. Đó là bình thường, không phải mất kết nối; dùng PING mỗi giây để kiểm tra, 5 giây không có PONG thì kết nối lại.
- Giải mã lỗi: gửi REQUEST_KEYFRAME (tối đa 2 lần mỗi giây), bỏ qua tới khung khóa kế tiếp.
- Vẽ bằng `CAMetalLayer`, `maximumDrawableCount = 2`, `displaySyncEnabled = false`. Mỗi luồng một việc: đọc mạng, giải mã, vẽ; không chặn luồng chính.

## 7. Cửa sổ, chuột, bàn phím
- Mặc định xin 1920x1080, 60 fps, 20 Mbps. Giữ tỉ lệ, viền đen khi lệch; có toàn màn hình và mức 1:1 tính theo pixel thật của màn Retina.
- Đổi tọa độ từ cửa sổ sang màn hình Linux: trừ viền đen, đảo trục y, giới hạn trong khung hình. Gộp các lần di chuột, tối đa một lần mỗi 4 ms; gửi vị trí mới nhất ngay trước mỗi lần bấm nút.
- Bản đầu con trỏ nằm sẵn trong video: ẩn con trỏ macOS khi ở trên vùng hình, để caps bit 0 bằng 0.
- Cuộn: `scrollingDeltaY` của macOS dương là cuộn lên nên phải đảo dấu. Bàn di chuột: cộng dồn, thử 10 điểm = 120 rồi chỉnh theo cảm giác. Giữ phần cuộn theo quán tính.
- Bàn phím dùng `keyDown`, `keyUp`, `flagsChanged`; gửi theo **vị trí phím vật lý**, không qua bộ gõ của macOS. Bỏ qua `isARepeat`, vì Linux tự lặp phím.
- macOS thường không gửi `keyUp` khi đang giữ Cmd: dùng `NSEvent.addLocalMonitorForEvents` để bắt, nếu không phím sẽ kẹt.
- Mặc định Cmd → Ctrl, Option → Alt, Ctrl → Ctrl; có tùy chọn Cmd → Super. Giữ lại cho app: Cmd+Q, Cmd+Ctrl+F.
- Caps Lock trên macOS chỉ báo đổi trạng thái: mỗi lần đổi, gửi một lần nhấn và một lần nhả.
- Cửa sổ mất tiêu điểm, máy ngủ hoặc ngắt kết nối: gửi RELEASE_ALL nếu còn kết nối, và xóa trạng thái phím trong app.

Bảng mã, dạng `mã macOS:mã evdev`:
- Chữ: A 0:30, B 11:48, C 8:46, D 2:32, E 14:18, F 3:33, G 5:34, H 4:35, I 34:23, J 38:36, K 40:37, L 37:38, M 46:50, N 45:49, O 31:24, P 35:25, Q 12:16, R 15:19, S 1:31, T 17:20, U 32:22, V 9:47, W 13:17, X 7:45, Y 16:21, Z 6:44.
- Số: 1 18:2, 2 19:3, 3 20:4, 4 21:5, 5 23:6, 6 22:7, 7 26:8, 8 28:9, 9 25:10, 0 29:11.
- Dấu: `-` 27:12, `=` 24:13, `[` 33:26, `]` 30:27, `\` 42:43, `;` 41:39, `'` 39:40, dấu huyền 50:41, `,` 43:51, `.` 47:52, `/` 44:53.
- Điều khiển: Return 36:28, Tab 48:15, Space 49:57, Backspace 51:14, Esc 53:1, Delete 117:111, Caps 57:58, Shift trái 56:42, Shift phải 60:54, Ctrl trái 59:29, Ctrl phải 62:97, Option trái 58:56, Option phải 61:100.
- Cmd: khi thành Ctrl là 55:29 và 54:97; khi thành Super là 55:125 và 54:126. Nếu Cmd và Ctrl cùng thành mã 29, chỉ gửi nhả khi cả hai đã nhả.
- Di chuyển: trái 123:105, phải 124:106, xuống 125:108, lên 126:103, Home 115:102, End 119:107, PageUp 116:104, PageDown 121:109.
- F1–F12: 122:59, 120:60, 99:61, 118:62, 96:63, 97:64, 98:65, 100:66, 101:67, 109:68, 103:87, 111:88.

## 8. Thứ tự làm
1. Bộ đọc và ghi gói, bộ tách Annex B, bảng phím, đổi tọa độ, kèm unit test.
2. Máy chủ giả lập; giải mã và hiện video từ nó.
3. Tìm `adb`, `forward`, kết nối lại, các thông báo lỗi.
4. Chuột, bàn phím, cuộn.
5. Bảng thông số bật bằng Cmd+Shift+I: fps, Mbps, thời gian giải mã, thời gian từ lúc nhận tới lúc hiện, thời gian PING khứ hồi, số khung bị bỏ.
6. Đóng gói `.app`, README tiếng Việt ngắn. Tới đây là bản 1.
7. Bản 2, chỉ làm sau khi bản 1 chạy với điện thoại thật: con trỏ vẽ tại Mac, clipboard, đổi độ phân giải theo cửa sổ. Âm thanh nằm ngoài phạm vi.

## 9. Máy chủ giả lập
- `tools/mock_server.py`, chỉ dùng thư viện chuẩn, nghe ở `127.0.0.1`; app có tham số `--connect HOST:PORT` để bỏ qua `adb`.
- Đọc file `.h265`, gom lát thành khung (khung mới khi `first_slice_segment_in_pic_flag` = 1), gửi 60 khung/giây theo mục 5, trả lời PING, in ra mọi sự kiện chuột và phím.
- Tạo file mẫu trên Mac (ffmpeg chỉ dùng để thử): `ffmpeg -f lavfi -i testsrc2=s=1920x1080:r=60 -t 10 -pix_fmt yuv420p -c:v libx265 -x265-params slices=2:bframes=0:keyint=600:repeat-headers=1 sample.h265`
- File mẫu này kiểm được 2 lát mỗi khung. Muốn kiểm màu, thêm ảnh có ô màu đã biết và mã hóa bằng ma trận BT.601. Luồng thật có ở điện thoại, `~/linux-cast/out.h265`; nhờ người dùng gửi nếu cần.
- Chế độ thử lỗi: ngắt giữa chừng, ngừng gửi hình 10 giây, chia gói thành mẩu TCP rất nhỏ, bỏ một khung.

## 10. Điều kiện hoàn thành bản 1
- Unit test đạt; chạy 10 phút với máy chủ giả lập không lỗi, bộ nhớ không tăng dần.
- 1080p60: thời gian từ lúc nhận đủ khung tới lúc giao cho Metal, mục tiêu trung bình dưới 10 ms. Báo số đo thật kể cả khi không đạt.
- Đỏ, xanh lá, xanh dương, trắng, đen lệch không quá 3 mức mỗi kênh.
- Ngắt rồi nối lại tự phục hồi; không kẹt phím sau Cmd+Tab, Cmd+C, hoặc rút cáp khi đang giữ phím.
- Báo cáo nói rõ phần nào chỉ thử với giả lập, phần nào đã thử với điện thoại thật.
