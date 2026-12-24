#!/data/data/com.termux/files/usr/bin/bash
# Tải mã Termux:X11 đúng phiên bản và áp bản vá linux-cast. Chạy lại để cập nhật bản vá.
set -e
cd ~/linux-cast
PATCH=$PWD/patches/linux-cast.patch
SRC=ref/termux-x11
APPLIED=ref/applied.patch   # bản vá đang dùng, để gỡ ra khi có bản mới

if [ -e $SRC/.setup-done ]; then
    cmp -s "$PATCH" $APPLIED && { echo "Mã nguồn đã mới nhất."; exit 0; }
    git -C $SRC apply -R "$PWD/$APPLIED"
    git -C $SRC apply "$PATCH"
    cp "$PATCH" $APPLIED
    echo "Đã áp bản vá mới."
    exit 0
fi
if [ -e $SRC ] && [ ! -e ref/.incomplete ]; then
    echo "$SRC là bản bạn tự quản lý, giữ nguyên."
    exit 0
fi
# Lần trước tải dở: thư mục này do chính script tạo ra, tải lại từ đầu
[ ! -e ref/.incomplete ] || rm -rf $SRC
mkdir -p $SRC
touch ref/.incomplete
git -C $SRC init -q
git -C $SRC remote add origin https://github.com/termux/termux-x11.git
git -C $SRC fetch -q --depth 1 origin cd8b72dc98039438f4e8695d04a93f54d7c83f6b
git -C $SRC checkout -q -b linux-cast FETCH_HEAD
git -C $SRC submodule update -q --init --depth 1 --jobs 8
git -C $SRC apply "$PATCH"
cp "$PATCH" $APPLIED
touch $SRC/.setup-done
rm -f ref/.incomplete
