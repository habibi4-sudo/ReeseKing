import json,os,math
A=os.path.dirname(os.path.abspath(__file__)); o=A+'/out/'; d=json.load(open(o+'layout.json')); 
c=[x for x in d if x[1]=='crown'][0][2]
# crop box: same numbers plug.py uses; recomputed from the ring if the file isn't there yet
box=json.load(open(o+'crownbox.json')) if os.path.exists(o+'crownbox.json') else [int(800-207),int(456-202),414,404]
f=lambda v:('%.1ff'%v)
def R(a,b): x0,x1=sorted((a[0],b[0])); y0,y1=sorted((a[1],b[1])); return '{ %s, %s, %s, %s }'%tuple(map(f,(x0,y0,x1-x0,y1-y0)))
C=[];S=[];K=[];W=[];B={}
long={'seqon':165,'texon':120,'eqon':140,'subon':150}
for k,i,p in d:
    if k=='knob': C.append('{ knob, king::%s, %s, %s, %s, %s, %s, %s, 0 }'%(i,f(p['p'][0]),f(p['p'][1]),f(p['q'][0]-p['p'][0]),f(p['b'][0]),f(p['b'][1]),f(p['bq'][0]-p['b'][0])))
    elif k=='led' and i=='license': LIC=p
    elif k=='led':
        r=p['q'][0]-p['p'][0]; id='-%d'%(int(i[4:])+1) if i.startswith('lane') else 'king::'+i
        C.append('{ led, %s, %s, %s, %s, 0, 0, 20.f, %s }'%(id,f(p['p'][0]),f(p['p'][1]),f(r),f(long.get(i,125 if i.endswith('on') else 85))))
    elif k in('vfader','hfader'): C.append('{ %s, king::%s, %s, %s, 0, %s, %s, 30.f, 0 }'%(k,i,f(p['p'][0]),f(p['p'][1]),f(p['q'][0]),f(p['q'][1])))
    elif k=='screen': S.append((i,'{ "%s", %s }'%(i,R(p['p'],p['q']))))
    elif k=='button': B[i]=R(p['p'],p['q'])
    elif k=='wheel': W.append(R(p['p'],p['q']))
    elif k in('white','black'):
        n=int(i); s=[0,2,4,5,7,9,11][n%7]+12*(n//7)+(1 if k=='black' else 0); K.append('{ %d, %s, %s }'%(s,'true' if k=='black' else 'false',R(p['p'],p['q'])))
names=[s[0] for s in S]
open(A+'/../plugins/ReeseKing/Layout.h','w').write('''// Written by art/make_layout.py from the 3D model: where everything sits on the 1600 x 1920 panel artwork. Don't edit by hand.
#pragma once
#include "Params.h"
namespace layout
{
inline constexpr int W = 1600, H = 1920;
enum Type { knob, led, vfader, hfader };
//  knob: x y r = top of the cap, bx by rb = its base (they differ: the camera sees the knobs in perspective)
//  fader: x y = lowest position, bx by = highest.   led: id -1 -2 -3 = the sequencer's NOTE / VEL / LEN pages, hit = clickable width
struct Control { Type type; int id; float x, y, r, bx, by, rb, hit; };
struct Screen { const char* id; float r[4]; };
struct Key { int semi; bool black; float r[4]; };
struct Crown { float x, y, r, gx, gy, gr; };      // orbit of the gem, then the glass
inline constexpr Control controls[] {
    '''+',\n    '.join(C)+'\n};\ninline constexpr Screen screens[] {\n    '+',\n    '.join(s[1] for s in S)+'\n};\n'
+'inline constexpr int presetScreen = %d, seqScreen = %d;\n'%(names.index('preset'),names.index('seq'))
+'inline constexpr Key keys[] {\n    '+',\n    '.join(K)+'\n};\n'
+'inline constexpr float wheels[2][4] { '+', '.join(W)+' };\n'
+'inline constexpr float skinButton[4] '+B['skin']+', menuButton[4] '+B['menu']+';\n'
+'inline constexpr float licenseButton[4] '+B['licensekey']+', licenseLed[3] { %s, %s, %s };\n'%tuple(map(f,(LIC['p'][0],LIC['p'][1],LIC['q'][0]-LIC['p'][0])))
+'inline constexpr Crown crown { %s, %s, %s, %s, %s, %s };\n'%tuple(map(f,(c['p'][0],c['p'][1],c['q'][0]-c['p'][0],c['b'][0],c['b'][1],c['bq'][0]-c['b'][0])))
+'inline constexpr float crownBox[4] { %s };\n'%', '.join(f(v) for v in box)
+'inline constexpr float keysTop = 1560;\n}\n')
print(len(C),names,box)
