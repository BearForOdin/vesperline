import re,bisect
m=[]
for l in open('obj/vesperline.map'):
    k=re.match(r'\s*\d{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{16})\s',l)
    if k: m.append((int(k[2],16)-0x140000000,k[1]))
m.sort(); A=[a for a,_ in m]
for l in open('crash.txt'):
    k=re.search(r'\+([0-9a-f]+)',l)
    if k:
        x=int(k[1],16); i=bisect.bisect_right(A,x)-1; print(l.strip()[:60],'->',m[i][1][:90],hex(x-m[i][0]))
