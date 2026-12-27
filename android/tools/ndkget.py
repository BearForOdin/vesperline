# Fetches only the ARM parts (64-bit and 32-bit) of the Android NDK out of the official zip, with HTTP range requests.
import sys,struct,zlib,os,urllib.request,concurrent.futures as cf
URL='https://dl.google.com/android/repository/android-ndk-r27c-windows.zip'; OUT=sys.argv[1]; MODE=sys.argv[2]
def rng(a,b):
    for k in range(4):
        try:
            r=urllib.request.Request(URL,headers={'Range':f'bytes={a}-{b}','User-Agent':'vesperline-assets/1.0'}); return urllib.request.urlopen(r,timeout=60).read()
        except Exception as e: err=e
    raise err
size=781511249; cache=os.path.join(OUT,'cd.bin')
if not os.path.exists(cache):
    t=rng(size-70000,size-1); i=t.rfind(b'PK\5\6'); n,cs,co=struct.unpack('<HII',t[i+10:i+20]); open(cache,'wb').write(rng(co,co+cs-1))
cd=open(cache,'rb').read(); fs=[]; p=0
while cd[p:p+4]==b'PK\1\2':
    m,=struct.unpack_from('<H',cd,p+10); crc,c,u,nl,xl,cl=struct.unpack_from('<IIIHHH',cd,p+16); lo,=struct.unpack_from('<I',cd,p+42); fs.append((cd[p+46:p+46+nl].decode(),m,crc,c,u,lo)); p+=46+nl+xl+cl
T='android-ndk-r27c/toolchains/llvm/prebuilt/windows-x86_64/'
def want(n):
    if n.endswith('/'): return False
    if n.startswith('android-ndk-r27c/sources/android/native_app_glue/'): return True
    if not n.startswith(T): return False
    q=n[len(T):]
    if q.startswith('bin/'): b=q[4:]; return b in('clang++.exe','ld.lld.exe','llvm-strip.exe','llvm-readelf.exe') or (b.endswith('.dll') and 'lldb' not in b)
    if q.startswith('lib/clang/'): return '/include/' in q and not any(k in q for k in('avx','amx','cuda','openmp','hlsl','opencl','riscv','sve','rvv')) or 'libclang_rt.builtins-aarch64-android' in q or 'libclang_rt.builtins-arm-android' in q or (('/aarch64/' in q or '/arm/' in q) and ('libunwind' in q or 'libatomic' in q))
    if q.startswith('sysroot/usr/include/'): r=q[20:]; return r.startswith(('c++','aarch64','arm-linux','android','asm-generic','bits','sys','linux','EGL','GLES','KHR','aaudio','machine','net','arpa','netinet')) or '/' not in r
    if q.startswith(('sysroot/usr/lib/aarch64-linux-android/','sysroot/usr/lib/arm-linux-androideabi/')): r=q.split('/',4)[4]; return r.startswith('29/') or r.startswith(('libc++_static','libc++abi','libunwind'))
    return False
W=sorted([f for f in fs if want(f[0])],key=lambda f:f[5]); print(len(fs),'files in archive,',len(W),'wanted, download',sum(f[3] for f in W)//1048576,'MB, unpacked',sum(f[4] for f in W)//1048576,'MB')
if MODE=='list':
    for f in sorted(W,key=lambda f:-f[3])[:14]: print(f[3]//1024,'KB',f[0][len('android-ndk-r27c/'):])
    sys.exit()
# neighbouring files share one request
G=[];
for f in W:
    e=f[5]+30+len(f[0])+64+f[3]
    if G and f[5]-G[-1][1]<200000 and e-G[-1][0]<24<<20: G[-1][1]=max(G[-1][1],e); G[-1][2].append(f)
    else: G.append([f[5],e,[f]])
def job(g):
    todo=[f for f in g[2] if not(os.path.exists(os.path.join(OUT,f[0][17:])) and os.path.getsize(os.path.join(OUT,f[0][17:]))==f[4])]
    if not todo: return 0
    d=rng(g[0],min(g[1],size-1))
    for n,m,crc,c,u,lo in todo:
        o=lo-g[0]; nl,xl=struct.unpack_from('<HH',d,o+26); o+=30+nl+xl; x=d[o:o+c]; x=zlib.decompress(x,-15) if m==8 else x
        if zlib.crc32(x)!=crc: raise SystemExit('bad crc '+n)
        q=os.path.join(OUT,os.path.normpath(n[17:]));
        if not os.path.abspath(q).startswith(os.path.abspath(OUT)): raise SystemExit('bad path')
        os.makedirs(os.path.dirname(q),exist_ok=True); open(q,'wb').write(x)
    return len(d)
with cf.ThreadPoolExecutor(3) as ex:
    t=0
    for k,b in enumerate(ex.map(job,G)): t+=b
print('done',t//1048576,'MB in',len(G),'requests')
