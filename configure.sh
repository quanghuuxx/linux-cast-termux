#!/data/data/com.termux/files/usr/bin/bash
# Cấu hình lại từ đầu (chỉ cần khi mất thư mục build); sau đó chạy build.sh
B="--target=aarch64-linux-android30 -I$HOME/linux-cast/phone/include"
F="$B -D_GNU_SOURCE=1 -include unistd.h -include malloc.h -Wno-macro-redefined -DSHMLBA=4096 -Dquad_t=int64_t -Du_quad_t=uint64_t"
mkdir -p ~/linux-cast/syslib; for l in EGL GLESv2 android mediandk z log; do ln -sf /system/lib64/lib$l.so ~/linux-cast/syslib/; done
cmake -G Ninja -S ~/linux-cast/ref/termux-x11/lorie/src/main/cpp -B ~/linux-cast/build -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_FLAGS="$F" -DCMAKE_CXX_FLAGS="$F" -DCMAKE_ASM_FLAGS="$B" -DCMAKE_EXE_LINKER_FLAGS="-L$HOME/linux-cast/syslib" -DAPPLICATION_ID=com.termux.x11 -DLOADER=x -DAIDL_HEADERS=x
