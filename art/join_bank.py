"""Puts the library together: assets/library/presets.gz.

  python3 art/join_bank.py new <folder>                      b0.txt ... b20.txt from  "king_test out --bank <n> 21"
  python3 art/join_bank.py regrade <folder> [extra.txt ...]  r*.txt from "king_test out --regrade <n> <parts>"; the order stays, extra banks go at the end

Projects remember a preset's position, so new sounds always go at the end.
"""
import sys,gzip,glob,os,re,collections
here=os.path.dirname(os.path.abspath(__file__)); mode,d,extra=sys.argv[1],sys.argv[2],sys.argv[3:]
seen=set(re.findall(r'\{ "[^"]+", "([^"]+)", \{ \{',open(here+'/../plugins/ReeseKing/Presets.cpp').read())); rows=[]
def add(line,rename=True):
    q=line.rstrip('\n').split('|')
    if len(q)<4: return
    for x in ('',' II',' III',' IV',' V'):
        if q[2]+x not in seen: q[2]+=x; break
        if not rename: raise SystemExit('twice: '+q[2])
    else: raise SystemExit('name used too often: '+q[2])
    seen.add(q[2]); rows.append('|'.join(q))
if mode=='new':
    for f in sorted(glob.glob(d+'/b*.txt'),key=lambda f:int(re.findall(r'b(\d+)\.txt',f)[0])):
        for l in open(f): add(l)
else:
    got=dict((int(a),b) for f in glob.glob(d+'/r*.txt') for a,b in (l.split('#',1) for l in open(f)))
    assert sorted(got)==list(range(min(got),min(got)+len(got))),'a part is missing'
    for i in sorted(got): add(got[i],False)
for f in extra:
    for l in open(f): add(l)
print(len(rows),collections.Counter(r.split('|')[0] for r in rows))
g=gzip.GzipFile(here+'/../assets/library/presets.gz','wb',9,mtime=0); g.write(('\n'.join(rows)+'\n').encode()); g.close()
