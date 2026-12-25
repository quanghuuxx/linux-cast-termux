"""Thử clipboard (caps bit 1, gói 0x05 và 0x89). Chạy bằng phone/cliptest.sh"""
import os,random,struct,subprocess,time
from fakemac import conn,pk,get,until,ck,R,rd
def h(b):
    x=5381
    for c in b: x=(x*33&0xffffffff)^c
    return '%d %d'%(len(b),x)
def hi(caps):
    s=conn(); s.sendall(pk(0x81,b'LCST'+struct.pack('<HHHHII',1,640,480,30,2000000,caps))); return s,struct.unpack('<HHHHB3xI',get(s)[2])
V=pk(0x85,struct.pack('<HB',29,1))+pk(0x85,struct.pack('<HB',47,1))+pk(0x85,struct.pack('<HB',47,0))+pk(0x85,struct.pack('<HB',29,0))
P=subprocess.Popen(['./phone/clip','paste'],stdout=subprocess.PIPE,text=True); assert P.stdout.readline()=='ready\n'
O=None
def own(b,piece=0,sel='CLIPBOARD'):
    global O
    if O: O.kill(); O.wait()
    open('clip.tmp','wb').write(b); O=subprocess.Popen(['./phone/clip','own','clip.tmp',str(piece),sel],stdout=subprocess.PIPE,text=True)
clips=lambda s,t: [p[2] for p in until(s,lambda p:p[0]==5,t) if p[0]==5]
vn='Tiếng Việt có dấu 😀 €\n\tdòng 2'.encode()
big=(''.join(random.choice('aăâđêôơư字😀 x\n') for _ in range(700000))).encode()[:1<<20].decode('utf8','ignore').encode()
big+=b'z'*((1<<20)-len(big))
s,a=hi(0); ck('caps 0 stays 0',a[5]==0); own(b'no'); ck('nothing sent without caps',not clips(s,.8)); s.close(); time.sleep(.3)
s,a=hi(3); ck('only bit 1 accepted',a[5]==2,a)
own(vn); g=clips(s,2); ck('Linux copy reaches the Mac',g==[vn],g)
for n,b,p in ('1 MiB at once',big,0),('1 MiB in pieces',big,60001),('small in pieces',vn,5):
    own(b,p); g=clips(s,4); ck(n,g==[b],[len(x) for x in g])
own(b'x'*((1<<20)+1)); g=clips(s,1); ck('over 1 MiB not sent',not g,[len(x) for x in g])
own(b'x'*((1<<20)+1),65536); g=clips(s,1); ck('over 1 MiB in pieces not sent',not g)
own(b''); ck('empty not sent',not clips(s,.6)); own(b'\xff\xfe bad'); ck('broken UTF-8 not sent',not clips(s,.6))
own(vn,0,'PRIMARY'); ck('PRIMARY not sent',not clips(s,.6)); w=subprocess.check_output(['./phone/clip','who'])
paste=lambda b: (s.sendall(pk(0x89,b)+V),P.stdout.readline().strip()==h(b))[1]
ck('paste right after clipboard',paste(vn)); ck('PRIMARY untouched',w!=b'0\n' and subprocess.check_output(['./phone/clip','who'])==w,w)
ck('same, 1 MiB',paste(big)); ck('100 times in a row',all(paste(('lần %d'%i).encode()*(i*37+1)) for i in range(100)))
paste(vn); s.sendall(pk(0x89,b'')+pk(0x89,b'y'*((1<<20)+1))+V); ck('empty and too long ignored',P.stdout.readline().strip()==h(vn))
ck('no echo',not clips(s,.8)); own(vn); ck('same text announced again: no echo',not clips(s,.8))
own(b'new'); ck('new copy sent',clips(s,2)==[b'new']); own(vn); ck('older Mac text copied later is sent',clips(s,2)==[vn])
s.sendall(pk(0x89,b'keep')); time.sleep(.2); s.close(); time.sleep(.5); s,a=hi(2); s.sendall(V); ck('still there after reconnect',P.stdout.readline().strip()==h(b'keep')); ck('nothing sent on connect',not clips(s,.6))
O.kill(); P.kill(); os.remove('clip.tmp'); print(sum(R),'/',len(R),'passed')
