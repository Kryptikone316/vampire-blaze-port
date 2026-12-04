"""langextract.py : writes lang/ui.en.txt, the list of every word the port speaks (id=English), from the sources:
L("id", "text") calls, the Line tables of options.c and the tutorial boxes of tutorial_text.c.
Run from the port's folder. Translators copy this file to ui.<code>.txt and translate what follows the '='."""
import re,sys,io
src={f:open(f,encoding='utf-8').read() for f in ['src/main.c','src/options.c','src/exitmenu.c','src/langpic.c','src/langsheets.c','src/tutorial_text.c']}
def unesc(s): return bytes(s,'utf-8').decode('unicode_escape').encode('latin1').decode('utf-8')
def cstr(s):
    # concatenated C string literals -> python string
    parts=re.findall(r'"((?:[^"\\]|\\.)*)"',s); return unesc(''.join(parts))
words={}
order=[]
def add(i,t):
    if i not in words: order.append(i)
    words[i]=t
lit=r'((?:\s*"(?:[^"\\]|\\.)*")+)'
for f,t in src.items():
    for m in re.finditer(r'\bL\(\s*"([a-z0-9._]+)"\s*,'+lit+r'\s*\)',t): add(m.group(1),cstr(m.group(2)))
    for m in re.finditer(r'\{\s*"((?:help|tip)\.[a-z0-9._]+)"\s*,'+lit+r'\s*\}',t): add(m.group(1),cstr(m.group(2)))
# the words painted over the game's pictures (langsheets.c)
for m in re.finditer(r'"([a-z0-9.]+)",\s*'+lit+r'\s*,\s*A_[LCR]',src['src/langsheets.c']): add(m.group(1),cstr(m.group(2)))
for m in re.finditer(r'CR\([^"]*"([a-z0-9.]+)",\s*"([^"]*)"',src['src/langsheets.c']): add(m.group(1),m.group(2))
# tutorial boxes
t=src['src/tutorial_text.c']
a=t.index('text_en[BOXES] = {'); b=t.index('};',a)
for m in re.finditer(r'\[(\d+)\]\s*=\s*'+lit,t[a:b]): add('tut.%s'%m.group(1),cstr(m.group(2)))
out=[]
sections=[('pic.','Words painted over the game\'s own pictures (title, config, pause)'),('go.','Game over screen'),('kc.','Key-config screen'),('sc.','Stage clear'),('stage.','Stage names (the banner at the start of a stage)'),('hud.','HUD (short: the numbers follow right after)'),('ps.','Player select'),('gal.','Gallery'),('ss.','Stage select'),('cr.','Credits (the roles; names stay)'),('demo.','The trial version\'s end message (| = new line)'),('opt.','Options screen'),('help.','How to play pages'),('tip.','Tips'),('hint.','Title screen'),('cache.','First-run screen'),('miss.','Missing files'),('unk.','Unknown files'),('any.','Misc'),('tut.','Tutorial (| = new line, ^ = red on/off, {n} = the original little picture n: keep these)')]
out.append('# Vampire Blaze (SF3500 port): the port\'s words. Lines are  id=text ; "|" starts a new line; keep {n} and ^ as they are.')
out.append('# Draft translations have not been checked by a native speaker.')
done=set()
for pre,title in sections:
    ids=[i for i in order if i.startswith(pre)]
    if not ids: continue
    out.append(''); out.append('# '+title)
    for i in ids: out.append('%s=%s'%(i,words[i])); done.add(i)
rest=[i for i in order if i not in done]
if rest:
    out.append(''); out.append('# Other')
    for i in rest: out.append('%s=%s'%(i,words[i]))
open('lang/ui.en.txt','w',encoding='utf-8').write('\n'.join(out)+'\n')
print(len(order),'words')
