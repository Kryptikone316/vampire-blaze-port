"""census.py <gamefile dir> : script command usage over all .EVD, against the cases in src/vm.c|collision.c|...
Script records: state 200 data events; from byte 4, 50 lines of 5 x i32. Heuristic (kept from ops.py)."""
import struct,sys,glob,collections,csv,re,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from evdump import load
G=sys.argv[1]
F=list(csv.reader(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','re','zge-ref','func.csv'),encoding='utf-8')))
base=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src')
v=open(base+'/vm.c').read(); src=v[v.index('static void execute('):]+open(base+'/vmx.c').read()
done=set()
for m in re.finditer(r'^\s*((?:case \d+:\s*)+)',src,re.M):
    done.update(int(x) for x in re.findall(r'case (\d+):',m[1]))
ops=collections.Counter(); where={}; lines=0
for f in sorted(glob.glob(G+'/*/*.EVD')):
    hdr,recs=load(f)
    for i,r in enumerate(recs):
        v=struct.unpack('<258i',r)
        if v[0]!=200: continue
        for L in range(50):
            ins=v[1+L*5:6+L*5]
            if ins[0]<=0 or ins[0]>300: continue
            ops[ins[0]]+=1; lines+=1; where.setdefault(ins[0],(os.path.basename(f),i,L))
print(len(ops),'distinct,',lines,'lines')
miss=0
for o in sorted(ops):
    mark=' ' if o in done else '*'
    if mark=='*': miss+=ops[o]
    print(f'{mark}{o:4d} x{ops[o]:5d} {F[o-1][0]:<18} {F[o-1][1][:60]}   {where[o][0]}:{where[o][1]}.{where[o][2]}')
print('lines using unwritten commands:',miss)
