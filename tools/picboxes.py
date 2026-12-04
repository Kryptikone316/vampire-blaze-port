"""picboxes.py <game BMP folder> <picture> [x0,y0,x1,y1] [gap]: lists the boxes of non-black pixels (words) in a picture,
for finding where the words are. Rows first (bands), then the groups in each band split by horizontal gaps of `gap` pixels."""
import sys,io
from PIL import Image
d=sys.argv[1]; name=sys.argv[2]
b=open(d+'/'+name,'rb').read()
if b[:1]==b'Z': b=b[1:]
im=Image.open(io.BytesIO(b)).convert('RGB'); px=im.load()
x0,y0,x1,y1=(0,0)+im.size
if len(sys.argv)>3 and sys.argv[3]!='-': x0,y0,x1,y1=map(int,sys.argv[3].split(','))
gap=int(sys.argv[4]) if len(sys.argv)>4 else 8
on=lambda x,y: px[x,y]!=(0,0,0)
rows=[y for y in range(y0,y1) if any(on(x,y) for x in range(x0,x1))]
bands=[];cur=None
for y in rows:
    if cur and y-cur[1]<=2: cur[1]=y
    else:
        if cur: bands.append(cur)
        cur=[y,y]
if cur: bands.append(cur)
print(im.size)
for a,b_ in bands:
    cols=[x for x in range(x0,x1) if any(on(x,y) for y in range(a,b_+1))]
    g=[];c=None
    for x in cols:
        if c and x-c[1]<=gap: c[1]=x
        else:
            if c: g.append(c)
            c=[x,x]
    if c: g.append(c)
    print('y %d-%d (h %d):'%(a,b_,b_-a+1),' '.join('x%d-%d'%(p,q) for p,q in g))
