# contact sheet of the walk tests: walksheet.py out.png rows cols x0 y0 x1 y1 (crop, as fractions)
import sys
from PIL import Image
out,rows,n=sys.argv[1],sys.argv[2],int(sys.argv[3]); c=[float(v) for v in sys.argv[4:8]] or [.3,.08,.7,.96]
W=1500//n; o=None
for y,k in enumerate(rows):
    for x in range(n):
        i=Image.open(f'obj/shots/{k}{x}.png').convert('RGB'); w,h=i.size; i=i.crop((int(w*c[0]),int(h*c[1]),int(w*c[2]),int(h*c[3]))); H=int(W*i.height/i.width); i=i.resize((W,H),Image.LANCZOS)
        if o is None: o=Image.new('RGB',(W*n,H*len(rows)))
        o.paste(i,(x*W,y*H))
o.save(out)
