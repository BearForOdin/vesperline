# Makes the one-file Windows download: dist/VESPERLINE.exe = vesperline.exe + every game file, compressed.
#   python tools/pack.py part N M   compress share N of M into obj/pk/c (kept, so a rebuild only does what changed)
#   python tools/pack.py            compress anything still missing and write the exe
import sys, os, glob, hashlib, struct, re, time
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); sys.path.insert(0, 'tools'); from lzms import comp, dec
CH = 4 << 20; CD = 'obj/pk/c'; os.makedirs(CD, exist_ok=True)
twice = set(re.findall(r'"([a-z0-9_]+)"', open('src/level.h').read())) | {'terrain'}   # read by the renderer and by the collision code
order = ['textures', 'terrain', *sorted(twice - {'terrain'}), 'sky0', 'kade', 'rook', 'sorel', 'arms_kade', 'arms_rook', 'arms_sorel', 'harrow', 'breaker', 'longfall', 'kestrel', 'tempest', 'hammerfall', 'thornlance', 'skitter', 'warden', 'bulwark', 'seer', 'cantor', 'pod', 'sky1', 'sky2']
files = [('shaders/' + os.path.basename(p), p) for p in sorted(glob.glob('src/shaders/*.hlsl*'))] + [('cache/' + os.path.basename(p), p) for p in sorted(glob.glob('dist/VESPERLINE-Windows/cache/*'))]
have = {os.path.splitext(os.path.basename(p))[0]: p for p in glob.glob('assets/pack/*')}; assert set(have) == set(order), set(have) ^ set(order)
files += [('assets/pack/' + os.path.basename(have[n]), have[n]) for n in order]
def chunk(d):
    p = f'{CD}/{hashlib.sha256(d).hexdigest()[:32]}'
    if not os.path.exists(p):
        c = comp(d); c = c if len(c) < len(d) else d; assert c is d or dec(c, len(d)) == d; open(p + '.t', 'wb').write(c); os.replace(p + '.t', p)
    return p
if sys.argv[1:2] == ['part']:
    n, m = int(sys.argv[2]), int(sys.argv[3]); t = time.time(); L = [(p, o) for _, p in files for o in range(0, os.path.getsize(p), CH)]
    for p, o in L[n::m]:
        if time.time() - t > 540: print('more to do'); break
        f = open(p, 'rb'); f.seek(o); chunk(f.read(CH))
    print('part', n, 'done', round(time.time() - t), 's'); sys.exit()
os.makedirs('dist', exist_ok=True); out = 'dist/VESPERLINE.exe'; exe = open('vesperline.exe', 'rb').read(); assert exe[:2] == b'MZ'; exe += bytes(-len(exe) % 16)
with open(out + '.t', 'wb') as o:
    o.write(exe); ix = b''; raw = 0
    for name, p in files:
        d = open(p, 'rb').read(); raw += len(d); s = os.path.splitext(os.path.basename(p))[0]; cs = [d[i:i + CH] for i in range(0, len(d), CH)]
        ix += struct.pack('<BBH', s in ('sky1', 'sky2'), 2 if s in twice else 1, len(name)) + name.encode() + struct.pack('<II', len(d), len(cs))
        for c in cs: b = open(chunk(c), 'rb').read(); ix += struct.pack('<QI', o.tell(), len(b)); o.write(b)
    at = o.tell(); o.write(ix + struct.pack('<QII', at, len(ix), len(files)) + b'VESPPAK1')
os.replace(out + '.t', out); print(f'{out}: {len(files)} files, {raw/1e6:.1f} MB packed into {os.path.getsize(out)/1e6:.1f} MB')
