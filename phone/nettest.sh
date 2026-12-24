cd ~/linux-cast; export CAST_SOCKET=linux-cast-test; rm -f ev.log; timeout -s KILL 55 ./build/linux-cast -t 50 -- :7 -ac -noreset > cast.log 2>&1 & S=$!
sleep 2; DISPLAY=:7 ./phone/evlog > ev.log 2>&1 & E=$!
sleep 1; DISPLAY=:7 timeout 50 python3 phone/fakemac.py; kill $E; pkill -P $S; wait 2>/dev/null
grep 'linux-cast:' cast.log | tail -20
