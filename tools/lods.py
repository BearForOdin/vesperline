import struct,sys,glob,os
def rd(p):
    b=open(p,'rb').read(); o=4
    def u():
        nonlocal o; v=struct.unpack_from('<I',b,o)[0]; o+=4; return v
    nb=u(); o+=nb*(16+4+24); o+=24; ns=u(); o+=ns*16; L=[]
    for l in range(u()):
        nv=u(); o+=nv*28; ni=u(); o+=ni*4; nl=u(); o+=nl*4; k=u(); subs=[struct.unpack_from('<5I',b,o+20*q) for q in range(k)]; o+=k*20; L.append((nv,ni//3,nl//2,k))
    return nb,L
for p in sorted(glob.glob('assets/pack/*.msh')):
    nb,L=rd(p); print('%-12s bones %2d '%(os.path.basename(p)[:-4],nb),'  '.join('%dv %dt %dl'%(a,b,c) for a,b,c,d in L))
