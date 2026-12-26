import json,os,sys,urllib.request,concurrent.futures as cf
UA={'User-Agent':'vesperline-assets/1.0'}
out=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','assets','src')
def get(u): return urllib.request.urlopen(urllib.request.Request(u,headers=UA),timeout=60).read()
sky=['belfast_sunset_puresky','kloofendal_overcast_puresky','kloppenheim_02_puresky']
tex=['dark_rock_02','gravelly_sand','rocks_ground_02','concrete_layers','metal_plate','green_metal_rust','rusty_metal_04','metal_plate_02','rock_boulder_dry','fabric_leather_02']
def one(j):
    kind,n=j; f=json.loads(get('https://api.polyhaven.com/files/'+n)); r=[]
    if kind=='h': L=[(f['hdri']['4k']['hdr']['url'],n+'.hdr')]
    else:
        L=[]
        for k,s in (('Diffuse','d'),('nor_dx','n'),('arm','arm'),('Displacement','h')):
            if k in f: L.append((f[k]['1k']['jpg']['url'],n+'_'+s+'.jpg'))
    for u,p in L:
        p=os.path.join(out,p)
        if not os.path.exists(p):
            b=get(u); open(p,'wb').write(b)
        r.append((os.path.basename(p),os.path.getsize(p)//1024))
    return r
with cf.ThreadPoolExecutor(6) as ex:
    for r in ex.map(one,[('h',s) for s in sky]+[('t',t) for t in tex]): print(r)
