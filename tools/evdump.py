"""evdump.py <file.EVD> [ids]: decoded header and one line per record (state, kind, layer, bmp, drawfn...)."""
import struct,sys,collections
def decode(b):
    n=struct.unpack('<I',b[:4])[0]-1
    out=bytearray(); i=4
    while i<len(b) and len(out)<n:
        c=b[i]
        if c==0 and i+1<len(b): out+=bytes(b[i+1]); i+=2
        else: out.append(c); i+=1
    return bytes(out)
def load(path,resolve=False):
    o=decode(open(path,'rb').read())
    hdr=struct.unpack('<6i',o[:24])
    n=(len(o)-24)//1032
    recs=[o[24+i*1032:24+(i+1)*1032] for i in range(n)]
    if resolve:     # kind 5 records stand for records of another file (as the engine does it)
        import os
        base=os.path.dirname(os.path.dirname(os.path.abspath(path)))
        cache={}
        for i in range(n):
            v=struct.unpack('<258i',recs[i])
            if v[0x404//4]!=5: continue
            first,count=v[1],v[2]
            name=recs[i][0x384:0x404].split(b'\0')[0].decode('cp932').strip().replace('\\','/').lstrip('./')
            if name not in cache: cache[name]=load(os.path.join(base,name),False)[1]
            src=cache[name]
            for k in range(count):
                if i+k<n and first+k<len(src): recs[i+k]=src[first+k]
    return hdr,recs
def f(v): return struct.unpack('<f',struct.pack('<i',v))[0]
if __name__=='__main__':
    hdr,recs=load(sys.argv[1]); print('header total,ndraw,ndata,nchar,charstart,x:',hdr,'records',len(recs))
    want=set(map(int,sys.argv[2:]))
    kinds=collections.Counter()
    for i,r in enumerate(recs):
        v=struct.unpack('<258i',r)
        kinds[(v[0],v[0x404//4])]+=1
        if want and i not in want: continue
        if not want and v[0]==0: continue
        print('%3d st%-4d kind%-3d layer%-4d bmp%-3d fn%-3d act%-2d src(%d,%d,%d,%d) wh(%d,%d) pos(%g,%g) blend%d zoom%g'%(
            i,v[0],v[0x404//4],v[0x24//4],v[0xc4//4],v[0xc0//4],v[0xd4//4],v[0x68//4],v[0x6c//4],v[0x70//4],v[0x74//4],v[0xcc//4],v[0xd0//4],f(v[0x54//4]),f(v[0x58//4]),v[0xb8//4],f(v[0xbc//4])))
    print(sorted(kinds.items()))
