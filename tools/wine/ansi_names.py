"""ansi_names.py <zip> <outdir>: unpack the archive's game folder so Wine (ANSI code page 1252, no
Japanese locale) can open the cp932 file names: each name's raw bytes are read as cp1252 text."""
import sys, zipfile, os
cp1252 = bytes(range(256)).decode('cp1252', errors='replace')
def dec(raw):
    out = []
    for b in raw:
        try: out.append(bytes([b]).decode('cp1252'))
        except UnicodeDecodeError: out.append(chr(b))   # 0x81 0x8d 0x8f 0x90 0x9d: Wine keeps the code point
    return ''.join(out)
z = zipfile.ZipFile(sys.argv[1]); out = sys.argv[2]
for i in z.infolist():
    raw = i.orig_filename.encode('cp437')
    name = dec(raw)
    parts = name.split('/')
    if parts[0] == 'vampireblaze' and len(parts) > 1 and parts[1] == 'gamefile':
        name = '/'.join(parts[2:])
    else:
        continue
    if not name or name.endswith('/'): continue
    p = os.path.join(out, name); os.makedirs(os.path.dirname(p), exist_ok=True)
    open(p, 'wb').write(z.read(i))
