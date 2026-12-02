"""vbop.py OP... : handler asm of script commands of Vampireblaze.exe;  vbop.py -a ADDR... : any function;
 vbop.py -g ID... / -s ID... : variable read / write handlers. Ends at the nop padding after a ret."""
import re,json,sys,os
here=os.path.dirname(os.path.abspath(__file__)); S=here+'/../re/'
L=open(S+'zg.asm').read().splitlines()
A={}
for n,l in enumerate(L):
    m=re.match(r'\s*([0-9a-f]+):\t(.*)',l)
    if m: A[int(m[1],16)]=n
runs=json.load(open(S+'runs.json'))
def tab(lo): 
    r=[r for r in runs if r['lo']==lo][0]; return {(int(a,16)-lo)//4:int(v,16) for a,v in r['t'].items()}
OP=tab(0xabc178); GET=tab(0x9cdb9c); SET=tab(0xa32b10)
def fn(addr,limit=3000):
    out=[];n=A[addr];prev_ret=False
    for l in L[n:n+limit]:
        t=l.split('\t',1)[1].strip() if '\t' in l else l
        if t=='nop' and prev_ret: break
        prev_ret=t.startswith('ret')
        if t=='nop': continue
        out.append(re.sub(r'DWORD PTR ','',l.strip()))
    return out
if __name__=='__main__':
    a=sys.argv[1:]; mode='op'
    if a and a[0] in('-a','-g','-s'): mode=a[0]; a=a[1:]
    for x in a:
        addr={'op':lambda:OP[int(x)],'-a':lambda:int(x,16),'-g':lambda:GET[int(x)],'-s':lambda:SET[int(x)]}[mode]()
        print('######',mode,x,hex(addr)); print('\n'.join(fn(addr)))
