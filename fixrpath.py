import sys
p=sys.argv[1]; d=open(p,'rb').read(); a=b'/data/data/com.termux/files/usr/bin/../../usr/lib:/system/lib64\0'; assert d.count(a)==1
open(p,'r+b').write(d.replace(a,b'/system/lib64'.ljust(len(a),b'\0')))
