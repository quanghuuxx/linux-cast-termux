import zlib,struct,sys
f=open(sys.argv[1],'rb'); f.readline(); W0,H0=map(int,f.readline().split()); f.readline(); d=f.read(); k=2 if len(sys.argv)<4 else int(sys.argv[3])
W,H=W0//k,H0//k
rows=b''.join(b'\0'+b''.join(d[(y*k*W0+x*k)*3:(y*k*W0+x*k)*3+3] for x in range(W)) for y in range(H))
c=lambda t,b:struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
open(sys.argv[2],'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',W,H,8,2,0,0,0))+c(b'IDAT',zlib.compress(rows))+c(b'IEND',b''))
