# abtest.sh TÊN "khoá=số,..." [display] : nén trang thử 9 giây rồi so màu khung cuối với ảnh gốc
cd ~/linux-cast; D=${3:-7}; T=$TMPDIR/ab$D; : > $T.ppm
CAST_FMT="$2" timeout -s KILL 20 ./build/linux-cast -t 18 -o $T.h265 -- :$D -ac -noreset > $T.log 2>&1 & S=$!; sleep 1.8
DISPLAY=:$D ./phone/hover ${N:-540} $T.ppm 6 & H=$!
for i in $(seq 150); do [ $(stat -c %s $T.ppm) = 6220817 ] && break; sleep .1; done; sleep .6
kill -9 $(pgrep -P $S); kill $H; wait 2>/dev/null
printf '%-26s ' "$1"; LD_LIBRARY_PATH=/system/lib64 ./phone/cdiff $T.h265 $T.ppm $T.out.ppm
