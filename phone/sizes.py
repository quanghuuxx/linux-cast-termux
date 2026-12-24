import sys,time,subprocess; sys.path.insert(0,'phone'); from fakemac import *
A=subprocess.Popen(['./phone/anim','3000'],stdout=subprocess.PIPE); time.sleep(.3)
for w,h in ((1920,1080),(1360,768),(1360,768),(1280,720),(1600,900),(2560,1440),(1920,1080)):
    s=conn(); a=hello(s,w,h); t0=time.time(); g=until(s,lambda p:0,2.5); print(a[1:3],'packets',len(g),'frames/s %.0f'%(sum(p[0]==3 for p in g)/2.5)); s.close(); time.sleep(.3)
A.kill()
