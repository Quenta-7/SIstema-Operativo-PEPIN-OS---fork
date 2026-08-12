import pty, os, subprocess, time, select, re
m,s=pty.openpty()
p=subprocess.Popen(["qemu-system-i386","-kernel","/tmp/opencode/ww/kernel_swt",
 "-drive","format=raw,file=/tmp/opencode/ww/disk_swt.img,if=ide","-display","curses"],
 stdin=s,stdout=s,stderr=s,close_fds=True)
def rd(w=0.5):
    time.sleep(w);o=b""
    while True:
        r,_,_=select.select([m],[],[],0.1)
        if not r: break
        try:d=os.read(m,8192)
        except OSError:break
        if not d:break
        o+=d
    return o
def wr(x):os.write(m,x.encode());time.sleep(0.2)
def cln(b):
    x=b.decode(errors="replace").replace("\x1b","")
    return re.sub(r"\[[0-9;]*[a-zA-Z]","",x)
rd(2)
wr("cd /bin\ntask1\n")
time.sleep(6)
t=cln(rd(2))
for ln in t.splitlines():
    if re.search(r"arga|DBG|create|ELF|path=", ln): print("L|",ln.strip()[:110])
try:p.terminate()
except:pass
