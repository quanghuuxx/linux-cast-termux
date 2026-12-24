"""Đóng vai app macOS để thử máy chủ linux-cast theo giao thức v1."""
import os,socket,struct,subprocess,time,re,sys
def conn():
    s=socket.socket(socket.AF_UNIX); s.settimeout(5); s.connect('\0'+os.environ.get('CAST_SOCKET','linux-cast')); return s
def pk(t,b=b''): return struct.pack('<BBHI',t,0,0,len(b))+b
def rd(s,n):
    b=b''
    while len(b)<n:
        c=s.recv(n-len(b))
        if not c: raise EOFError
        b+=c
    return b
def get(s):
    t,f,_,n=struct.unpack('<BBHI',rd(s,8)); return t,f,rd(s,n)
def hello(s,w=1920,h=1080,fps=60,br=20000000):
    s.sendall(pk(0x81,b'LCST'+struct.pack('<HHHHII',1,w,h,fps,br,0))); t,f,b=get(s); assert t==1; return struct.unpack('<HHHHB3xI',b)
def until(s,want,sec=3):
    end=time.time()+sec; got=[]
    while time.time()<end:
        s.settimeout(max(.01,end-time.time()))
        try: p=get(s)
        except (TimeoutError,socket.timeout): break
        got.append(p)
        if want(p): break
    return got
log=lambda:open('ev.log').read().splitlines()
R=[]
def ck(n,ok,x=''): R.append(ok); print('OK  ' if ok else 'FAIL',n,x)
def step(s,data,wait=.4): 
    k=len(log()); s.sendall(data); time.sleep(wait); return log()[k:]
def closed(s,sec):
    s.settimeout(sec)
    try:
        while s.recv(65536): pass
        return True
    except ConnectionError: return True
    except (TimeoutError,socket.timeout): return False
mv=lambda x,y:pk(0x82,struct.pack('<ff',x,y)); bt=lambda b,d:pk(0x83,bytes([b,d])); ky=lambda c,d:pk(0x85,struct.pack('<HB',c,d))
if __name__=='__main__':
    s=conn(); a=hello(s); ck('hello 1080p',a==(1,1920,1080,60,1,0),a)
    g=until(s,lambda p:p[0]==3); ts=[p[0] for p in g]; ck('config then keyframe',ts[:1]==[2] and ts[-1]==3 and g[-1][1]&1,ts)
    vid=open('net.h265','wb'); [vid.write(p[2] if p[0]==2 else p[2][12:]) for p in g]
    until(s,lambda p:0,.5)
    e=step(s,mv(500,300)); ck('move',e[-1:]==['move 500 300'],e)
    e=step(s,bt(1,1)+bt(1,0)+bt(3,1)+bt(3,0)); ck('buttons',[x[:13].strip() for x in e]==['button 1 down','button 1 up a','button 3 down','button 3 up a'],e)
    e=step(s,pk(0x84,struct.pack('<ff',0,120))); ck('scroll +120 = down (5)',[x.split(' at')[0] for x in e]==['button 5 down','button 5 up'],e)
    e=step(s,pk(0x84,struct.pack('<ff',0,-120))); ck('scroll -120 = up (4)',[x.split(' at')[0] for x in e]==['button 4 down','button 4 up'],e)
    e=step(s,ky(42,1)+ky(30,1)+ky(30,0)+ky(42,0)); ck('Shift+A',[x.split()[1:4] for x in e]==[['50','down','Shift_L'],['38','down','A'],['38','up','A'],['50','up','Shift_L']],e)
    e=step(s,ky(105,1)+ky(105,0)+ky(125,1)+ky(125,0)); ck('Left, Super',[x.split()[3] for x in e]==['Left','Left','Super_L','Super_L'],e)
    e=step(s,pk(0x86,'ađ€'.encode()),.8); ck('text',[x.split()[3] for x in e if ' down' in x and 'Shift' not in x and 'ISO' not in x]==['a','dstroke','EuroSign'],e)
    d=ky(48,1)+pk(0x7f,b'x'*70000)+ky(48,0); k=len(log())
    for i in range(0,64): s.sendall(d[i:i+1])
    s.sendall(d[64:]); time.sleep(.5); ck('split bytes + unknown packet skipped',[x.split()[3] for x in log()[k:]]==['b','b'],log()[k:])
    s.sendall(mv(float('nan'),5)+pk(0x83,bytes([9,1]))+ky(60000,1)); 
    q=[]
    for i in range(20):
        t=time.time(); s.sendall(pk(0x8a,struct.pack('<Q',i))); g=until(s,lambda p:p[0]==6); assert g[-1][2]==struct.pack('<Q',i); q.append((time.time()-t)*1e3)
    ck('bad values ignored, ping',True,'avg %.2f ms max %.2f'%(sum(q)/20,max(q)))
    until(s,lambda p:0,.4); g=until(s,lambda p:0,.6); ck('still screen sends nothing',not g,len(g))
    s.sendall(pk(0x88)); g=until(s,lambda p:p[0]==3,2); ck('keyframe on still screen',bool(g) and g[-1][0]==3 and g[-1][1]&1,[(p[0],p[1]) for p in g])
    k=len(log()); s.sendall(ky(29,1)+bt(1,1)); time.sleep(.3); s.close(); time.sleep(.8); e=log()[k:]; ck('cable pulled: key and button released',any('37 up' in x for x in e) and any('button 1 up' in x for x in e),e)
    s=conn(); a=hello(s,1366,768,60); ck('reconnect, new size',a[1:3]==(1352,768),a)
    A=subprocess.Popen(['./phone/anim','700'],stdout=subprocess.PIPE); n=0; seq=[]; t0=time.time(); vid2=open('net2.h265','wb')
    for p in until(s,lambda p:time.time()-t0>5,6):
        if p[0]==2: vid2.write(p[2])
        if p[0]==3: seq.append(struct.unpack('<QI',p[2][:12])[1]); vid2.write(p[2][12:])
    ck('streaming: >50 fps, no gaps',len(seq)>250 and seq==list(range(len(seq))),'%.0f fps'%(len(seq)/5))
    s.sendall(pk(0x87)); s2=conn(); a=hello(s2); ck('second client takes over',closed(s,3) and a[1]==1920)
    A.kill(); A=subprocess.Popen(['./phone/anim','2000','noise'],stdout=subprocess.PIPE); g=until(s2,lambda p:0,2); mb=sum(len(p[2]) for p in g)*8/2e6
    time.sleep(6); ck('client that stops reading is dropped',closed(s2,1),'%.0f Mbps'%mb)
    s=conn(); hello(s); g=until(s,lambda p:p[0]==3); time.sleep(1); k=time.time(); s.sendall(pk(0x8a,b'12345678')); until(s,lambda p:p[0]==6); print('     ping under noise after 1 s stall %.0f ms'%((time.time()-k)*1e3)); 
    q=[]
    for i in range(20): k=time.time(); s.sendall(pk(0x8a,b'12345678')); until(s,lambda p:p[0]==6); q.append((time.time()-k)*1e3); time.sleep(.03)
    print('     ping under noise avg %.1f max %.1f ms'%(sum(q)/20,max(q))); s.close(); A.kill()
    s=conn(); s.sendall(pk(0x81,b'XXXX'+b'\0'*16)); ck('bad magic refused',closed(s,2))
    s=conn(); t=time.time(); ck('silent client dropped',closed(s,6),'%.1f s'%(time.time()-t))
    s=conn(); a=hello(s); ck('still works after all that',a[1]==1920 and until(s,lambda p:p[0]==3)[-1][0]==3); s.close()
    print(sum(R),'/',len(R),'passed')
