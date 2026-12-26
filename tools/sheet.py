import sys
from PIL import Image
out,cols,w=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); fs=sys.argv[4:]
ims=[Image.open(f).convert('RGB') for f in fs]; h=int(w*ims[0].height/ims[0].width); rows=(len(ims)+cols-1)//cols
s=Image.new('RGB',(cols*w,rows*h))
for i,m in enumerate(ims): s.paste(m.resize((w,h),Image.LANCZOS),((i%cols)*w,(i//cols)*h))
s.save(out,quality=90)
