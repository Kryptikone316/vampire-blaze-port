# Extract the opcode / variable-read / variable-write handler tables of a ZG-Engine runtime
# from re/zg.asm (objdump -d -M intel --no-show-raw-insn <exe>). The tables are filled by long
# runs of "mov ds:ADDR, 0x4xxxxx" at startup: the three biggest runs are found automatically
# and told apart by their size and by which one holds the handler of the 'if' opcode.
import re,json,os
S=os.environ.get('ZG_RE') or next((d for d in (os.path.join(os.path.dirname(os.path.abspath(globals().get('__file__','-'))),'..','re'),'re') if os.path.isdir(d)),'re')+os.sep
L=open(S+'zg.asm').read().splitlines()
st=re.compile(r'\s*[0-9a-f]+:\s+mov\s+(?:DWORD PTR )?ds:0x([0-9a-f]+),(0x[0-9a-f]+|e..)$')
ld=re.compile(r'\s*[0-9a-f]+:\s+mov\s+(e..),0x(4[0-5][0-9a-f]{4})$')
runs=[];cur=None;regs={}
for i,l in enumerate(L):
    m=ld.match(l)
    if m: regs[m[1]]=int(m[2],16); continue
    m=st.match(l)
    if not m: continue
    a=int(m[1],16)
    v=int(m[2],16) if m[2].startswith('0x') else regs.get(m[2])
    if v is None or not (0x401000<=v<0x452000): continue
    if cur and i-cur['last']<=6 and cur['lo']-0x2000<=a<=cur['hi']+0x2000:
        cur['t'][a]=v;cur['last']=i;cur['lo']=min(cur['lo'],a);cur['hi']=max(cur['hi'],a)
    else:
        if cur: runs.append(cur)
        cur={'t':{a:v},'last':i,'lo':a,'hi':a,'first':i}
if cur: runs.append(cur)
runs=[r for r in runs if len(r['t'])>150]
for r in runs: print('run',hex(r['lo']),hex(r['hi']),'entries',len(r['t']),'lines',r['first'],r['last'])
json.dump([{'lo':r['lo'],'hi':r['hi'],'t':{hex(k):hex(v) for k,v in r['t'].items()}} for r in runs],open(S+'runs.json','w'))
