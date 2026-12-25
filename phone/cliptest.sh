# Thử clipboard trên màn hình :6, không đụng phiên đang chạy
cd ~/linux-cast; export CAST_SOCKET=linux-cast-clip DISPLAY=:6
timeout -s KILL 60 ${BIN:-./build/linux-cast} -t 55 -- :6 -ac -noreset > clip.log 2>&1 & S=$!
sleep 2; timeout 50 python3 phone/cliptest.py; pkill -P $S; wait 2>/dev/null; grep -vE ' fps,|connected' clip.log | tail -5
