# The 3D model of the panel (Blender as a Python module: pip install bpy numpy pillow).
#   for k in oxblood porcelain verdigris warehouse; do python3 art/make_panel.py $k 1600 30 art/out; done
#   python3 art/make_layout.py && python3 art/pack_skins.py <skin> ...
# A new skin: add a line to SK below, its name to skins() in PluginEditor.cpp and to the list in CMakeLists.txt. Then make_panel, pack_skins, build, make_thumbs.
import bpy, bmesh, math, sys, random
from math import pi,sin,cos,radians
skin=sys.argv[1]; W=int(sys.argv[2]); S=int(sys.argv[3]); out=sys.argv[4]
import os; HERE=os.path.dirname(os.path.abspath(__file__)); F=HERE+'/fonts/'
G=__import__('glob').glob
def font(n): return bpy.data.fonts.load(G(F+n)[0])
SK={
 # body, deck, plate, knob, edge/accent metal, glow, ink, floor  : (rgb, metallic, rough)
 'oxblood':dict(body=((.018,.017,.018),.85,.38),deck=((.16,.008,.012),.35,.42),plate=((.03,.028,.029),.8,.42),knob=((.012,.012,.013),.6,.28),acc=((.72,.46,.17),1,.27),glow=(1,.03,.015),ink=(.86,.72,.5),floor=(.035,.012,.013),world=.10),
 'porcelain':dict(body=((.78,.76,.71),0,.16),deck=((.02,.05,.24),.1,.22),plate=((.80,.78,.73),0,.18),knob=((.02,.045,.2),.1,.14),acc=((.80,.80,.82),1,.16),glow=(.01,.13,1),gs=1.7,logo=(.012,.03,.2),ink=(.02,.045,.2),floor=(.42,.47,.56),world=.35,inkdeck=(.85,.88,.95)),
 'verdigris':dict(body=((.10,.33,.28),.35,.62),deck=((.035,.022,.016),.4,.5),plate=((.12,.36,.31),.35,.6),knob=((.10,.035,.016),.95,.32),acc=((.78,.32,.15),1,.25),glow=(1,.2,.004),gs=1.3,ink=(.93,.86,.68),floor=(.03,.06,.055),world=.14,patina=True),
 'warehouse':dict(body=((.24,.24,.235),0,.85),deck=((.028,.03,.03),.2,.6),plate=((.15,.15,.147),0,.8),knob=((.02,.021,.021),.1,.5),acc=((.55,.57,.58),1,.3),glow=(.3,1,.004),gs=1.0,logo=(.9,.91,.88),ink=(.95,.96,.93),floor=(.13,.135,.13),world=.2,inkdeck=(.75,.78,.74),patina=True),
 # pat = pattern on the body, plat = pattern on the plates (kept quiet, the labels sit on it), light = lamp strength, wk / bk = keys
 'carbon':dict(body=((.022,.022,.024),.4,.3),deck=((.012,.012,.013),.5,.4),plate=((.035,.035,.037),.7,.4),knob=((.01,.01,.011),.5,.25),acc=((.9,.62,.02),.25,.3),glow=(1,.55,.0),gs=1.25,ink=(.95,.93,.86),logo=(.95,.6,.01),floor=(.05,.05,.052),world=.13,light=1.45,pat='carbon'),
 'walnut':dict(body=((.2,.075,.028),0,.34),deck=((.035,.02,.014),.1,.5),plate=((.75,.64,.47),0,.42),knob=((.045,.022,.014),0,.25),acc=((.72,.47,.2),1,.24),glow=(1,.36,.05),gs=1.2,ink=(.055,.026,.014),logo=(.85,.72,.5),floor=(.12,.085,.06),world=.2,light=1.1,inkdeck=(.9,.8,.62),pat='wood',c2=(.055,.018,.007),bk=(.03,.014,.009)),
 'marble':dict(body=((.012,.012,.014),0,.1),deck=((.03,.024,.016),.6,.35),plate=((.014,.014,.016),0,.12),knob=((.75,.73,.69),0,.15),acc=((.86,.6,.25),1,.18),glow=(1,.62,.3),gs=1.3,ink=(.95,.83,.6),logo=(.97,.8,.45),floor=(.1,.095,.09),world=.16,light=1.3,pat='marble',plat='marbleq',c2=(.9,.72,.42)),
 'magma':dict(body=((.022,.018,.017),0,.8),deck=((.02,.007,.004),0,.7),plate=((.032,.027,.026),.1,.72),knob=((.014,.012,.012),.3,.45),acc=((.16,.13,.12),1,.42),glow=(1,.13,.004),gs=1.6,ink=(.95,.78,.62),logo=(.97,.9,.82),floor=(.03,.012,.008),world=.1,light=1.5,pat='lava'),
 'glacier':dict(body=((.55,.76,.88),.05,.12),deck=((.03,.12,.2),.2,.2),plate=((.72,.87,.94),.05,.16),knob=((.84,.93,.97),.1,.1),acc=((.86,.94,1),1,.12),glow=(.0,.62,1),gs=1.5,ink=(.01,.09,.17),logo=(.01,.12,.24),floor=(.5,.66,.76),world=.35,light=.8,inkdeck=(.85,.95,1),pat='ice',c2=(.14,.42,.62)),
 'amethyst':dict(body=((.085,.018,.17),.85,.26),deck=((.02,.004,.045),.4,.35),plate=((.11,.03,.21),.8,.3),knob=((.03,.008,.06),.6,.2),acc=((.92,.5,.42),1,.2),glow=(.5,.06,1),gs=1.9,ink=(.97,.84,.9),logo=(.98,.72,.62),floor=(.05,.025,.09),world=.18,light=1.5),
 'vapor':dict(body=((.95,.16,.5),.1,.22),deck=((.025,.01,.09),.2,.3),plate=((.05,.022,.16),.3,.3),knob=((.02,.5,.62),.3,.18),acc=((.35,.9,.95),1,.18),glow=(1,.03,.5),gs=1.7,ink=(.72,.97,1),logo=(.99,.95,.75),floor=(.2,.07,.3),world=.26,light=.95,pat='sunset',c2=(.04,.3,.85)),
 'midas':dict(body=((.92,.6,.17),1,.2),deck=((.012,.01,.008),.2,.3),plate=((.018,.015,.012),.5,.28),knob=((.9,.58,.17),1,.2),acc=((.98,.7,.27),1,.14),glow=(1,.72,.38),gs=1.4,ink=(.98,.78,.4),logo=(.02,.014,.008),floor=(.035,.022,.01),world=.3,light=1.2,pat='hammered',env=True),
 'camo':dict(body=((.115,.125,.055),0,.75),deck=((.018,.02,.012),0,.7),plate=((.07,.078,.042),.1,.68),knob=((.018,.019,.015),.1,.5),acc=((.13,.13,.11),1,.45),glow=(1,.02,.01),gs=1.5,ink=(.87,.85,.68),logo=(.87,.84,.66),floor=(.09,.095,.06),world=.17,light=1.35,pat='camo'),
 'chrome':dict(body=((.82,.84,.87),1,.07),deck=((.01,.01,.012),.3,.2),plate=((.66,.68,.71),.25,.3),knob=((.012,.012,.014),.3,.12),acc=((.93,.95,.98),1,.05),glow=(.75,.9,1),gs=1.5,ink=(.008,.009,.012),logo=(.01,.011,.015),floor=(.2,.22,.26),world=.3,light=.95,inkdeck=(.9,.93,.97),pat='liquid',env=True),
 'bubblegum':dict(body=((.95,.36,.52),0,.14),deck=((.98,.86,.88),0,.2),plate=((.99,.66,.74),0,.16),knob=((.25,.8,.68),0,.12),acc=((.99,.97,.95),0,.12),glow=(1,.03,.28),gs=1.7,ink=(.32,.02,.11),logo=(.99,.97,.96),floor=(.7,.45,.55),world=.36,light=.72,inkdeck=(.4,.03,.15),bk=(.2,.68,.58)),
 'scrapyard':dict(body=((.27,.1,.04),.35,.78),deck=((.03,.028,.027),.6,.6),plate=((.1,.09,.085),.7,.55),knob=((.04,.036,.034),.7,.5),acc=((.4,.27,.18),1,.5),glow=(.0,.95,.62),gs=1.2,ink=(.88,.84,.74),logo=(.8,.77,.7),floor=(.1,.075,.06),world=.17,light=1.35,pat='rust',c2=(.12,.125,.13)),
 'serpent':dict(body=((.02,.16,.06),.45,.28),deck=((.006,.022,.01),.3,.35),plate=((.012,.05,.024),.6,.38),knob=((.008,.018,.011),.5,.22),acc=((.8,.6,.22),1,.22),glow=(.02,1,.18),gs=1.3,ink=(.86,.9,.62),logo=(.97,.82,.36),floor=(.02,.06,.035),world=.15,light=1.5,pat='scales',c2=(.004,.03,.012)),
 'nebula':dict(body=((.02,.015,.06),.2,.22),deck=((.004,.004,.016),.1,.3),plate=((.022,.02,.06),.4,.3),knob=((.012,.012,.03),.5,.18),acc=((.55,.62,.85),1,.18),glow=(.12,.55,1),gs=1.6,ink=(.86,.9,1),logo=(.92,.94,1),floor=(.02,.016,.05),world=.14,light=1.3,pat='space'),
 'blueprint':dict(body=((.012,.085,.3),0,.55),deck=((.006,.045,.17),0,.6),plate=((.014,.1,.34),0,.55),knob=((.01,.06,.23),0,.4),acc=((.86,.92,.98),0,.45),glow=(.72,.9,1),gs=1.35,ink=(.93,.96,1),logo=(.95,.97,1),floor=(.012,.07,.24),world=.3,light=.95,pat='grid',plat='grid',wk=(.8,.86,.93),bk=(.01,.06,.23)),
}[skin]
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene; col=sc.collection
def mat(name,rgb,m,r,bump=.0,scale=30,var=.0,coat=0,rgb2=None):
    M=bpy.data.materials.new(name); M.use_nodes=True; n=M.node_tree.nodes; l=M.node_tree.links
    b=[x for x in n if x.type=='BSDF_PRINCIPLED'][0]
    b.inputs['Base Color'].default_value=(*rgb,1); b.inputs['Metallic'].default_value=m; b.inputs['Roughness'].default_value=r
    b.inputs['Coat Weight'].default_value=coat; b.inputs['Coat Roughness'].default_value=.08
    tc=n.new('ShaderNodeTexCoord'); no=n.new('ShaderNodeTexNoise'); no.inputs['Scale'].default_value=scale; no.inputs['Detail'].default_value=8
    l.new(tc.outputs['Object'],no.inputs['Vector'])
    if var:
        mr=n.new('ShaderNodeMapRange'); mr.inputs[1].default_value=.3; mr.inputs[2].default_value=.7; mr.inputs[3].default_value=max(.05,r-var); mr.inputs[4].default_value=min(1,r+var)
        l.new(no.outputs[0],mr.inputs[0]); l.new(mr.outputs[0],b.inputs['Roughness'])
    if bump:
        bp=n.new('ShaderNodeBump'); bp.inputs['Strength'].default_value=bump; bp.inputs['Distance'].default_value=.03
        l.new(no.outputs[0],bp.inputs['Height']); l.new(bp.outputs[0],b.inputs['Normal'])
    if rgb2:
        n2=n.new('ShaderNodeTexNoise'); n2.inputs['Scale'].default_value=.9; n2.inputs['Detail'].default_value=10; n2.inputs['Roughness'].default_value=.68
        l.new(tc.outputs['Object'],n2.inputs['Vector']); cr=n.new('ShaderNodeValToRGB'); cr.color_ramp.elements[0].position=.36; cr.color_ramp.elements[1].position=.62
        cr.color_ramp.elements[0].color=(*rgb2,1); cr.color_ramp.elements[1].color=(*rgb,1)
        l.new(n2.outputs[0],cr.inputs[0]); l.new(cr.outputs[0],b.inputs['Base Color'])
    return M
def emit(name,rgb,s):
    M=bpy.data.materials.new(name); M.use_nodes=True; n=M.node_tree.nodes; n.clear()
    e=n.new('ShaderNodeEmission'); e.inputs[0].default_value=(*rgb,1); e.inputs[1].default_value=s
    o=n.new('ShaderNodeOutputMaterial'); M.node_tree.links.new(e.outputs[0],o.inputs[0]); return M
b2=tuple(c*.55 for c in SK['body'][0]) if SK.get('patina') else None
rough=SK['body'][2]>.3
def pattern(M,kind,c1,c2,bump_only=False):
    n=M.node_tree.nodes; l=M.node_tree.links; b=[x for x in n if x.type=='BSDF_PRINCIPLED'][0]; tc=n.new('ShaderNodeTexCoord').outputs['Object']
    def N(t,**k):
        q=n.new('ShaderNode'+t)
        for a,v in k.items(): setattr(q,a,v)
        return q
    def scaled(x,y,z,rot=0):
        m=N('Mapping'); m.inputs['Scale'].default_value=(x,y,z); m.inputs['Rotation'].default_value=(0,0,rot); l.new(tc,m.inputs[0]); return m.outputs[0]
    def noise(v,sc,det=8,ro=.6,dist=0):
        q=N('TexNoise'); q.inputs['Scale'].default_value=sc; q.inputs['Detail'].default_value=det; q.inputs['Roughness'].default_value=ro; q.inputs['Distortion'].default_value=dist; l.new(v,q.inputs['Vector']); return q.outputs[0]
    def ramp(f,stops,const=False):
        q=N('ValToRGB'); e=q.color_ramp; e.interpolation='CONSTANT' if const else 'LINEAR'
        while len(e.elements)<len(stops): e.elements.new(.5)
        for el,(p_,c) in zip(e.elements,sorted(stops)): el.position=p_; el.color=(*c,1) if len(c)==3 else c
        l.new(f,q.inputs[0]); return q.outputs[0]
    def math_(op,a,b_=0):
        q=N('Math',operation=op)
        for i_,v in enumerate((a,b_)):
            if hasattr(v,'node'): l.new(v,q.inputs[i_])
            else: q.inputs[i_].default_value=v
        return q.outputs[0]
    def bump(h,st,dist=.04):
        for k_ in list(b.inputs['Normal'].links): l.remove(k_)
        q=N('Bump'); q.inputs['Strength'].default_value=st; q.inputs['Distance'].default_value=dist; l.new(h,q.inputs['Height']); l.new(q.outputs[0],b.inputs['Normal'])
    def color(c):
        for k_ in list(b.inputs['Base Color'].links): l.remove(k_)
        l.new(c,b.inputs['Base Color'])
    sep=N('SeparateXYZ'); l.new(tc,sep.inputs[0]); X,Y,Z=sep.outputs
    mix=lambda a,b_,t:tuple(a[i]*(1-t)+b_[i]*t for i in range(3))
    if kind=='carbon':        # twill weave: over two, under two
        f=5.2; u=math_('FLOOR',math_('MULTIPLY',X,f)); v=math_('FLOOR',math_('MULTIPLY',Y,f)); sel=math_('LESS_THAN',math_('FLOORED_MODULO',math_('ADD',u,v),4),2)
        fx_=math_('SINE',math_('MULTIPLY',X,f*2*pi*4)); fy_=math_('SINE',math_('MULTIPLY',Y,f*2*pi*4)); th=math_('ADD',math_('MULTIPLY',sel,fx_),math_('MULTIPLY',math_('SUBTRACT',1,sel),fy_))
        color(ramp(sel,[(0,(.012,.012,.013)),(1,(.055,.055,.06))])); bump(math_('ADD',math_('MULTIPLY',sel,1.2),math_('MULTIPLY',th,.25)),.35,.02); b.inputs['Coat Weight'].default_value=1; b.inputs['Coat Roughness'].default_value=.04
    elif kind=='wood':
        # long grain running across the front, with a few wide cathedral arches
        a=noise(scaled(.055,.75,1),1.5,5,.55,.5); rings=math_('PINGPONG',math_('MULTIPLY',a,9),.5); g=noise(scaled(.5,14,1),2.2,8,.7); f=math_('ADD',math_('MULTIPLY',rings,1.05),math_('MULTIPLY',g,.55)); color(ramp(f,[(.2,c2),(.5,mix(c1,c2,.5)),(.92,c1)])); bump(g,.1,.015); b.inputs['Coat Weight'].default_value=.8
    elif kind in('marble','marbleq'):
        a=noise(tc,.17,9,.52,.7); v1=math_('ABSOLUTE',math_('SUBTRACT',a,.5)); a2=noise(tc,.36,8,.5,.9); v2=math_('ABSOLUTE',math_('SUBTRACT',a2,.47)); q=1 if kind=='marble' else .13; fade=math_('MULTIPLY',noise(tc,.5,3),1.5)
        m1=math_('SUBTRACT',1,math_('MINIMUM',math_('MULTIPLY',v1,95),1)); m2=math_('MULTIPLY',math_('SUBTRACT',1,math_('MINIMUM',math_('MULTIPLY',v2,170),1)),.35); f=math_('MINIMUM',math_('MULTIPLY',math_('MULTIPLY',math_('ADD',m1,m2),fade),q),1); color(ramp(f,[(0,c1),(.35,mix(c1,c2,.3)),(1,c2)]))
    elif kind in('liquid','hammered'):      # mirror metal needs something to bend: slow waves, or hammer marks
        if kind=='liquid': bump(noise(tc,.2,1,.3,.5),.55,.8)
        else:
            d=N('TexVoronoi',feature='SMOOTH_F1'); d.inputs['Scale'].default_value=2.1; l.new(tc,d.inputs['Vector']); bump(d.outputs[0],.38,.13)
    elif kind=='lava':
        d=N('TexVoronoi',feature='DISTANCE_TO_EDGE'); d.inputs['Scale'].default_value=.95; wob=N('VectorMath',operation='ADD'); nz=N('TexNoise'); nz.inputs['Scale'].default_value=1.6; nz.inputs['Detail'].default_value=6; l.new(tc,nz.inputs['Vector']); sc_=N('VectorMath',operation='SCALE'); l.new(nz.outputs[1],sc_.inputs[0]); sc_.inputs['Scale'].default_value=.7; l.new(tc,wob.inputs[0]); l.new(sc_.outputs[0],wob.inputs[1]); l.new(wob.outputs[0],d.inputs['Vector'])
        hot=ramp(d.outputs[0],[(0,(1,.42,.04)),(.022,(1,.09,.004)),(.05,(.12,.004,0)),(.085,(0,0,0))]); l.new(hot,b.inputs['Emission Color'])
        inside=lambda ax,c_,h_:math_('LESS_THAN',math_('ABSOLUTE',math_('SUBTRACT',ax,c_)),h_)      # the rock stays cool behind the names
        box=math_('MAXIMUM',math_('MULTIPLY',inside(X,-4.85,2.95),inside(Y,10.4,1.0)),math_('MULTIPLY',inside(X,.35,2.65),inside(Y,-9.62,.42))); l.new(math_('MULTIPLY',math_('SUBTRACT',1,math_('MULTIPLY',box,.93)),2.2),b.inputs['Emission Strength']); bump(math_('ADD',math_('MINIMUM',math_('MULTIPLY',d.outputs[0],5),1),math_('MULTIPLY',noise(tc,6),.5)),.75,.12)
    elif kind=='ice':
        a=noise(tc,.55,10,.6,1.2); d=N('TexVoronoi',feature='DISTANCE_TO_EDGE'); d.inputs['Scale'].default_value=.55; l.new(tc,d.inputs['Vector']); cr=math_('SUBTRACT',1,math_('MINIMUM',math_('MULTIPLY',d.outputs[0],45),1)); m=N('Mix',data_type='RGBA'); l.new(math_('MULTIPLY',cr,.75),m.inputs[0]); l.new(ramp(a,[(.3,c2),(.55,c1),(.75,(.9,.97,1))]),m.inputs[6]); m.inputs[7].default_value=(.97,1,1,1); color(m.outputs[2]); b.inputs['Coat Weight'].default_value=1; b.inputs['Coat Roughness'].default_value=.03
    elif kind=='sunset':
        t=math_('ADD',math_('DIVIDE',Y,25),.53); color(ramp(t,[(.0,c2),(.38,(.4,.1,.75)),(.68,c1),(1,(1,.5,.2))])); b.inputs['Coat Weight'].default_value=1
    elif kind=='camo':
        a=noise(scaled(1,1.5,1),.62,3,.5,.6); c=noise(scaled(1.3,1,1),.8,3,.5,.4); m=N('Mix',data_type='RGBA'); l.new(math_('GREATER_THAN',c,.565),m.inputs[0]); l.new(ramp(a,[(0,(.022,.026,.013)),(.41,(.085,.1,.035)),(.51,(.2,.17,.085)),(.61,(.052,.028,.013))],True),m.inputs[6]); m.inputs[7].default_value=(.03,.045,.016,1); color(m.outputs[2])
    elif kind=='rust':
        a=noise(tc,.7,12,.68,.5); color(ramp(a,[(.34,c2),(.45,(.17,.075,.035)),(.55,c1),(.66,(.42,.15,.035)),(.78,(.12,.04,.02))])); bump(math_('ADD',a,math_('MULTIPLY',noise(tc,9,8,.7),.35)),.7,.09); l.new(ramp(a,[(.36,(.3,.3,.3)),(.5,(.9,.9,.9))]),b.inputs['Roughness'])
    elif kind=='scales':     # overlapping diamonds
        f=2.3; u=math_('MULTIPLY',X,f); v=math_('MULTIPLY',Y,f*.72); p1=math_('PINGPONG',math_('ADD',u,v),.5); p2=math_('PINGPONG',math_('SUBTRACT',u,v),.5); e=math_('MULTIPLY',math_('MULTIPLY',p1,p2),4); tilt=math_('FRACT',math_('ADD',math_('ADD',u,v),0)); h=math_('POWER',e,.4); band=noise(scaled(1,.8,1),.5,3,.5,.8)
        t=math_('MULTIPLY',h,math_('ADD',.25,math_('MULTIPLY',band,1.5))); color(ramp(t,[(.08,c2),(.5,mix(c1,c2,.35)),(.95,(.12,.42,.1))])); bump(math_('ADD',h,math_('MULTIPLY',tilt,.12)),.7,.09)
    elif kind=='space':
        a=noise(tc,.28,12,.62,1.1); c=ramp(a,[(.32,(.004,.004,.02)),(.46,(.05,.015,.17)),(.56,(.3,.03,.32)),(.64,(.05,.2,.6)),(.76,(.35,.75,.95))]); color(c); st=N('TexVoronoi'); st.inputs['Scale'].default_value=5.5; l.new(tc,st.inputs['Vector']); dots=math_('LESS_THAN',st.outputs[0],.075); pick=math_('MULTIPLY',dots,noise(tc,3,2)); m=N('Mix',data_type='RGBA'); l.new(math_('MINIMUM',math_('MULTIPLY',pick,2),1),m.inputs[0]); l.new(c,m.inputs[6]); m.inputs[7].default_value=(4,4,4,1); l.new(m.outputs[2],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=.45; b.inputs['Coat Weight'].default_value=1
    elif kind=='grid':
        def lines(step,w_): return math_('MAXIMUM',*(math_('LESS_THAN',math_('ABSOLUTE',math_('SUBTRACT',math_('FLOORED_MODULO',math_('DIVIDE',ax,step),1),.5)),w_/step) for ax in(X,Y)))
        f=math_('MINIMUM',math_('ADD',math_('MULTIPLY',lines(.5,.009),.12 if not bump_only else .05),math_('MULTIPLY',lines(2.5,.016),.32 if not bump_only else .12)),1); color(ramp(f,[(0,c1),(1,(.8,.9,1))]))
B=mat('body',*SK['body'],bump=.35 if rough else 0,scale=9,var=.1 if rough else .03,coat=0 if rough else .6,rgb2=b2)
D=mat('deck',*SK['deck'],bump=.12,scale=60,var=.08)
P=mat('plate',*SK['plate'],bump=.3 if rough else 0,scale=12,var=.1 if rough else .03,coat=0 if rough else .6,rgb2=b2)
if 'pat' in SK: pattern(B,SK['pat'],SK['body'][0],SK.get('c2'))
if 'plat' in SK: pattern(P,SK['plat'],SK['plate'][0],SK.get('c2'),True)
K=mat('knob',*SK['knob'],var=.06,coat=.4,scale=20)
A=mat('acc',*SK['acc'],bump=.08,scale=40,var=.1)
BLK=mat('blk',(.006,.006,.007),0,.35)
GL=mat('glass',(.004,.004,.005),0,.04,coat=1)
g_=SK.get('gs',1.6); GLOW=emit('glow',SK['glow'],g_); GLOW2=emit('glow2',SK['glow'],g_*.9)
INK=mat('ink',SK['ink'],0,.5); INKD=mat('inkd',SK.get('inkdeck',SK['ink']),0,.5)
def obj(name,me,mats,loc=(0,0,0)):
    o=bpy.data.objects.new(name,me); col.objects.link(o); o.location=loc
    for m in mats: me.materials.append(m)
    return o
def bevel(o,w,seg=3,mi=-1):
    m=o.modifiers.new('b','BEVEL'); m.width=w; m.segments=seg; m.limit_method='ANGLE'; m.angle_limit=radians(35); m.material=mi
def prism(name,pts,z0,z1,mats,bw=.06,seg=3,mi=1,smooth=True):
    bm=bmesh.new(); v=[bm.verts.new((x,y,z0)) for x,y in pts]; f=bm.faces.new(v)
    r=bmesh.ops.extrude_face_region(bm,geom=[f]); bmesh.ops.translate(bm,verts=[e for e in r['geom'] if isinstance(e,bmesh.types.BMVert)],vec=(0,0,z1-z0))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new(name); bm.to_mesh(me)
    o=obj(name,me,mats); 
    if bw: bevel(o,bw,seg,mi if len(mats)>1 else -1)
    return o
def octa(x0,y0,x1,y1,c): return [(x0+c,y0),(x1-c,y0),(x1,y0+c),(x1,y1-c),(x1-c,y1),(x0+c,y1),(x0,y1-c),(x0,y0+c)]
def lathe(name,prof,mats,loc,n=96,rf=None,mfun=None):
    bm=bmesh.new(); rings=[]
    for r,z in prof:
        rings.append([bm.verts.new((r*(rf(t,r,z) if rf else 1)*cos(t),r*(rf(t,r,z) if rf else 1)*sin(t),z)) for t in [2*pi*i/n for i in range(n)]])
    for j in range(len(rings)-1):
        for i in range(n):
            f=bm.faces.new((rings[j][i],rings[j][(i+1)%n],rings[j+1][(i+1)%n],rings[j+1][i])); f.smooth=True
            if mfun: f.material_index=mfun(j)
    f=bm.faces.new(rings[-1]); 
    if mfun: f.material_index=mfun(len(rings)-1)
    me=bpy.data.meshes.new(name); bm.to_mesh(me); me.set_sharp_from_angle(angle=radians(40)); return obj(name,me,mats,loc)
def text(s,x,y,z,size,fnt,m,al='CENTER',ext=.01,sp=1.0,bev=0,rz=0,w=None):
    c=bpy.data.curves.new(s,'FONT'); c.body=s; c.font=fnt; c.size=size; c.align_x=al; c.align_y='CENTER'; c.extrude=ext; c.space_character=sp; c.bevel_depth=bev; c.bevel_resolution=2
    o=bpy.data.objects.new(s,c); col.objects.link(o); o.location=(x,y,z); o.rotation_euler=(0,0,rz); c.materials.append(m)
    return o
LG=mat('logo',SK['logo'],0 if SK.get('env') else .1,.7 if SK.get('env') else .2,coat=0 if SK.get('env') else .6) if 'logo' in SK else A
Fl=font('Anton-Regular.ttf'); Ft=font('ArchivoBlack-Regular.ttf'); Fs=bpy.data.fonts.load(HERE+'/../assets/fonts/SairaStencilOne.ttf'); Fb=bpy.data.fonts.load(HERE+'/../assets/fonts/BarlowSemiCondensed-Bold.ttf')

import random
random.seed(4)
def L(t,x,y,z,size=.3,m=None,al='CENTER',f=None,sp=1.02): return text(t,x,y,z,size,f or Fb,m or INK,al,.008,sp)
def ticks(x,y,z,r,val,n):
    a0=radians(225);a1=radians(-45); bm=bmesh.new(); w=.045*r
    for i in range(n+1):
        t=a0+(a1-a0)*i/n; c_,s_=cos(t),sin(t)
        q=[(r*1.17,-w),(r*1.33,-w),(r*1.33,w),(r*1.17,w)]
        f=bm.faces.new([bm.verts.new((u*c_-v*s_,u*s_+v*c_,0)) for u,v in q]); f.material_index=0 if i/n<=val+.001 else 1
    me=bpy.data.meshes.new('tk'); bm.to_mesh(me); obj('tk',me,[GLOW,K],(x,y,z))
REC=[]; HOLD=[]
def rec(kind,id,**k): REC.append((kind,id,k))
def led(id,x,y,z=1.6,r_=.085):
    lathe('led',[(r_*1.5,0),(r_*1.5,.025),(r_*1.1,.03),(r_,.03),(r_,.05),(r_*.6,.065)],[BLK],(x,y,z),n=24); rec('led',id,p=(x,y,z+.06),q=(x+r_,y,z+.06))
def knob(id,x,y,r,label,z=1.6,ink=None,ls=.34):
    h=r*1.25 if r>.5 else r*1.45
    lathe('sk',[(r*1.4,0),(r*1.4,.05),(r*1.1,.07)],[BLK],(x,y,z),n=64); ticks(x,y,z+.085,r,-1,24 if r>.4 else 14); rec('knob',id,p=(x,y,z+.95*h),q=(x+r*.86,y,z+.95*h),b=(x,y,z+.085),bq=(x+r,y,z+.085),n=24 if r>.4 else 14)
    g=10 if r>.4 else 8
    rf=lambda t,R,zz:1-(.085*max(0,cos(g*t))**3 if .15*h<zz<.86*h else 0)
    lathe('kn',[(r*1.07,.06),(r*1.07,.08+.08*h),(r*.98,.2*h),(r*.95,.22*h),(r*.88,.82*h),(r*.84,.9*h),(r*.78,.95*h),(r*.73,.95*h),(r*.69,.92*h),(r*.35,.90*h)],[K,A],(x,y,z),n=128 if r>.4 else 80,rf=rf,mfun=lambda j:1 if j in(0,1,6) else 0)
    L(label,x,y-r*1.38-.21,z+.012,ls,ink)
def panel(x0,y0,x1,y1,title=None,lid=None,z=1.6,c=.3,al='LEFT'):
    prism('pan',octa(x0,y0,x1,y1,c),1.2,z,[P,A],.08,4)
    if title:
        tx=x0+c+.05
        if lid: led(lid,tx+.05,y1-.3,z); tx+=.25
        text(title,tx,y1-.3,z+.012,.29,Ft,INK,'LEFT',.008,1.06)
def screen(id,x0,y0,x1,y1,z=1.6):
    rec('screen',id,p=(x0,y0,z+.145),q=(x1,y1,z+.145))
    prism('sf',octa(x0-.09,y0-.09,x1+.09,y1+.09,.13),z-.02,z+.13,[BLK,A],.035,2)
    prism('sg',octa(x0,y0,x1,y1,.08),z,z+.142,[GL],0); return z+.15
def curve(pts,z,th=.018,m=None):
    c=bpy.data.curves.new('w','CURVE'); c.dimensions='3D'; c.bevel_depth=th; s=c.splines.new('POLY'); s.points.add(len(pts)-1)
    for i,(x,y) in enumerate(pts): s.points[i].co=(x,y,z,1)
    o=bpy.data.objects.new('w',c); col.objects.link(o); c.materials.append(m or GLOW)
def fn(f,x0,x1,cy_,z,n=160,th=.018): curve([(x0+(x1-x0)*i/n,cy_+f(i/n)) for i in range(n+1)],z,th)
def rects(rs,z,m):
    bm=bmesh.new()
    for x0,y0,x1,y1 in rs: bm.faces.new([bm.verts.new(p) for p in((x0,y0,0),(x1,y0,0),(x1,y1,0),(x0,y1,0))])
    me=bpy.data.meshes.new('r'); bm.to_mesh(me); obj('r',me,[m],(0,0,z))
def crown(cx_,cy_,z,w_,m,ext=.06,bev=.012):      # the OCR Audio crown, traced from assets/ocr_crown_mask.png
    import cv2,numpy as np
    im=cv2.imread(HERE+'/../assets/ocr_crown_mask.png',cv2.IMREAD_UNCHANGED); im=im[...,3] if im.ndim==3 and im.shape[2]==4 else (im if im.ndim==2 else im[...,0])
    im=cv2.GaussianBlur(im,(0,0),max(1,im.shape[1]/400)); bw=(im>127).astype('uint8'); cs,_=cv2.findContours(bw,cv2.RETR_CCOMP,cv2.CHAIN_APPROX_NONE)
    al=np.concatenate(cs)[:,0,:]; x0,y0=al.min(0); x1,y1=al.max(0); k=w_/(x1-x0); c=bpy.data.curves.new('ocr','CURVE'); c.dimensions='2D'; c.fill_mode='BOTH'; c.extrude=ext; c.bevel_depth=bev; c.bevel_resolution=2
    for q in cs:
        if len(q)<40: continue
        q=cv2.approxPolyDP(q,max(.6,(x1-x0)/900),True)[:,0,:]; sp=c.splines.new('POLY'); sp.points.add(len(q)-1); sp.use_cyclic_u=True
        for i,(x,y) in enumerate(q): sp.points[i].co=((x-(x0+x1)/2)*k,-(y-(y0+y1)/2)*k,0,1)
    c.materials.append(m); o=bpy.data.objects.new('ocr',c); col.objects.link(o); o.location=(cx_,cy_,z); return o
# ---------- body
TOP=2.5
def tapered(): return octa(-9.3,-9.6,9.3,11.6,1.5)
body=prism('body',tapered(),-1.5,TOP,[B],0)
cut=prism('cut',octa(-8.35,-8.75,8.35,9.25,.45),1.2,4,[D],0)
m=body.modifiers.new('c','BOOLEAN'); m.object=cut; m.operation='DIFFERENCE'; m.solver='EXACT'; cut.hide_render=True; cut.hide_viewport=True
bevel(body,.24,5)
prism('deck',octa(-8.32,-8.72,8.32,9.22,.45),1.1,1.21,[D],0)
for sx in(-1,1):   # shoulder armour, stacked in three segments
    for (y0,y1) in((3.7,9.3),(-2.1,3.4),(-8.0,-2.4)):
        pts=[(sx*8.95,y0),(sx*10.05,y0+.55),(sx*10.05,y1-.55),(sx*8.95,y1)]
        prism('arm',pts if sx>0 else pts[::-1],-.8,3.0,[P,A],.16,4)
        for k_ in range(3):
            ym=(y0+y1)/2+(k_-1)*.62; prism('slot',octa(sx*9.55-.26,ym-.13,sx*9.55+.26,ym+.13,.1),2.99,3.03,[BLK],0)
    lathe('bolt',[(.34,0),(.34,.16),(.27,.23)],[A],(sx*8.15,10.75,TOP),n=6)
# header
crown(-7.06,10.72,TOP+.07,.98,LG,.07); text('THE',-7.06,9.92,TOP+.05,.56,Fl,LG,'CENTER',.05,1.1,.008)
text('REESE KING',-6.35,10.36,TOP+.12,1.62,Fl,LG,'LEFT',.12,1.08,.016)
prism('scrF',octa(1.9,9.82,7.55,10.98,.2),TOP-.05,TOP+.22,[P,A],.06)
prism('scr',octa(2.08,9.98,7.37,10.82,.14),TOP,TOP+.235,[GL],0)
rec('screen','preset',p=(2.08,9.98,TOP+.24),q=(7.37,10.82,TOP+.24))
for n_,x in(('skin',-.72),('menu',.86)):
    prism('hb',octa(x-.68,10.1,x+.68,10.72,.13),TOP-.05,TOP+.24,[P,A],.05); L(n_.upper(),x,10.41,TOP+.25,.36); rec('button',n_,p=(x-.68,10.1,TOP+.24),q=(x+.68,10.72,TOP+.24))
# ---------- row 1 : source, crown, filter
panel(-8.05,3.75,-2.95,8.95,'SOURCE')

for i,(yy,nm) in enumerate(((7.55,'WAVE 1'),(6.0,'WAVE 2'))):
    screen('wave%d'%(i+1),-7.7,yy-.5,-6.0,yy+.5); knob('w%d'%(i+1),-5.05,yy+.06,.39,nm); knob('oct%d'%(i+1),-3.72,yy+.06,.32,'OCT')
for id,x,l in(('voices',-7.15,'VOICES'),('spread',-6.0,'SPREAD'),('mix',-4.85,'MIX'),('drift',-3.7,'DRIFT')): knob(id,x,4.72,.32,l)
panel(2.95,3.75,8.05,8.95,'FILTER')
screen('filter',3.3,7.25,7.7,8.2)
knob('cutoff',4.45,6.35,.6,'CUTOFF'); knob('bite',6.55,6.35,.6,'BITE')
for id,x,l in(('fenv',3.7,'ENV'),('fkey',4.85,'KEY'),('fdrive',6.0,'DRIVE'),('ftype',7.15,'TYPE')): knob(id,x,4.72,.32,l)
# crown
cx,cy,cz=0,6.35,1.2; Z=1.0
lathe('cb',[(2.72,0),(2.72,.42),(2.6,.52),(2.42,.52),(2.38,.3),(2.1,.3)],[P,A],(cx,cy,cz),n=160,mfun=lambda j:1 if j==1 else 0)
lathe('gr',[(2.36,.3),(2.36,.38),(2.12,.38)],[GLOW],(cx,cy,cz),n=160)
CD=[]
c_=lathe('cd',[(2.06,.2),(2.06,1.0),(1.96,1.12),(1.85,1.16),(1.5,1.16),(1.44,1.1),(1.40,.95),(1.2,.95)],[K,A],(cx,cy,cz),n=192,rf=lambda t,R,z:1-(.03*(.5+.5*cos(48*t)) if R>2.0 else 0),mfun=lambda j:1 if j in(4,5) else 0)
CD.append((c_,0))
for i in range(12):
    t=pi/2+2*pi*i/12; bm=bmesh.new(); w=.33
    base=[(1.53,-w),(1.97,-w),(1.97,w),(1.53,w)]; top=[(1.68,-.08),(1.86,-.08),(1.86,.08),(1.68,.08)]
    vb=[bm.verts.new((x,y,1.14)) for x,y in base]; vm=[bm.verts.new((x,y,1.34)) for x,y in base]; vt=[bm.verts.new((x,y,1.95)) for x,y in top]; bm.faces.new(vt)
    for a_,b_ in((vb,vm),(vm,vt)):
        for j in range(4): bm.faces.new((a_[j],a_[(j+1)%4],b_[(j+1)%4],b_[j]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('sp'); bm.to_mesh(me); o=obj('sp',me,[A],(cx,cy,cz)); o.rotation_euler=(0,0,t); bevel(o,.03,3); CD.append((o,t))
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32,ring_count=16,radius=.15,location=(cx+1.77*cos(t),cy+1.77*sin(t),cz+2.05)); q=bpy.context.object; q.data.materials.append(A); bpy.ops.object.shade_smooth(); CD.append((q,('orb',t)))
lathe('gls',[(1.42,.92),(1.42,.99),(1.38,1.01)],[GL],(cx,cy,cz),n=128)
rec('crown','crown',p=(cx,cy,cz+2.05),q=(cx+1.77,cy+1.77,cz+2.05),b=(cx,cy,cz+1.02),bq=(cx+1.38,cy+1.38,cz+1.02),o=(cx,cy,cz+.38),oq=(cx+2.72,cy+2.72,cz+.38))
# ---------- row 2 : motion, sequencer
panel(-8.05,1.05,-.12,3.52,'MOTION')
led('lsync',-1.62,3.22); L('SYNC',-1.42,3.22,1.612,.31,al='LEFT')
screen('lfo',-7.72,1.4,-5.85,2.75)
for id,x,l in(('lrate',-4.98,'RATE'),('ldepth',-3.92,'DEPTH'),('lamp',-2.86,'AMP'),('lpitch',-1.80,'PITCH'),('lphase',-.74,'PHASE')): knob(id,x,2.26,.35,l)
panel(.12,1.05,8.05,3.52,'SEQUENCER','seqon')
screen('seq',.48,1.4,5.6,2.85)
for i,l in enumerate(('NOTE','VEL','LEN')):
    x=5.0+i*1.02; led('lane%d'%i,x,3.22); L(l,x+.17,3.22,1.612,.31,al='LEFT')
knob('step',6.35,2.26,.35,'STEP'); knob('swing',7.42,2.26,.35,'SWING')
fx=[('PHASER','ph',['RATE','DEPTH']),('CHORUS','ch',['RATE','WIDTH']),('SATURATE','sa',['HEAT','MIX']),('DISTORT','di',['GAIN','TONE']),('CRUSH','cr',['BITS','RATE']),('NOTCH','no',['FREQ','SWEEP']),('MORPH','mo',['FREQ','BLEND']),('DELAY','de',['TIME','FDBK','MIX']),('REVERB','re',['SIZE','MIX']),('SPACE','sp',['TYPE','MIX'])]
for r_ in range(2):
    W_=[3.05]*5 if r_==0 else [2.85,2.85,3.8,2.85,2.85]; gap=(16.1-sum(W_))/4; x=-8.05; y1=.83-r_*1.98
    for c_ in range(5):
        n_,pid,ks=fx[r_*5+c_]; panel(x,y1-1.83,x+W_[c_],y1,n_,pid+'on',c=.22)
        for i,l in enumerate(ks): knob(pid+l.lower(),x+W_[c_]*(i+.5)/len(ks)*.9+W_[c_]*.05,y1-.98,.3,l,ls=.33)
        x+=W_[c_]+gap
panel(-8.05,-5.75,.9,-3.2,'TEXTURE','texon'); screen('texture',-7.72,-5.4,-3.95,-4.0)
for id,x,l in(('txlevel',-3.28,'LEVEL'),('txpitch',-2.26,'PITCH'),('txstart',-1.24,'START'),('txloop',-.22,'LOOP')): knob(id,x,-4.52,.34,l)
led('txrev',-2.75,-3.5); L('REVERSE',-2.57,-3.5,1.612,.31,al='LEFT'); led('txstretch',-1.05,-3.5); L('STRETCH',-.87,-3.5,1.612,.31,al='LEFT')
panel(1.14,-5.75,8.05,-3.2,'EQUALIZER','eqon'); screen('eq',1.5,-5.4,4.75,-4.0)
for id,x,l in(('eqlow',5.40,'LOW'),('eqmid',6.43,'MID'),('eqhigh',7.46,'HIGH')): knob(id,x,-4.52,.34,l)
def vf(id,x,y0,y1,l):
    prism('vt',octa(x-.08,y0,x+.08,y1,.03),1.58,1.63,[BLK],0); rec('vfader',id,p=(x,y0,1.64),q=(x,y1,1.64)); L(l,x,y0-.25,1.612,.34)
def vcap(x,yy): return [prism('vc',octa(x-.23,yy-.15,x+.23,yy+.15,.05),1.66,2.05,[A],.05,3)]
for x0,t_,pid in((-8.05,'AMP ENV','a'),(-4.72,'FILTER ENV','f')):
    panel(x0,-8.55,x0+3.15,-5.95,t_)
    for i,l in enumerate('ADSR'): vf(pid+l.lower(),x0+.5+i*.72,-7.95,-6.65,l)
panel(-1.38,-8.55,4.0,-5.95,'THE THRONE','subon'); L('MONO SUB',3.72,-6.25,1.612,.31,al='RIGHT')
prism('trk',octa(-1.05,-7.98,1.85,-7.72,.08),1.58,1.64,[BLK],0); rec('hfader','sublevel',p=(-.68,-7.85,1.645),q=(1.48,-7.85,1.645))
rects([(-.68+i*.216-.015,-7.45,-.68+i*.216+.015,-7.35) for i in range(11)],1.605,INK); L('SUB LEVEL',-1.05,-7.0,1.612,.34,al='LEFT')
def hcap(x):
    o=[prism('cap',octa(x-.35,-8.25,x+.35,-7.45,.09),1.68,2.3,[A],.08,4)]
    for d in(-.2,-.12,.12,.2): o.append(prism('g',[(x+d-.018,-8.18),(x+d+.018,-8.18),(x+d+.018,-7.52),(x+d-.018,-7.52)],2.295,2.31,[BLK],0))
    return o
knob('subshape',2.55,-7.18,.34,'SHAPE'); knob('suboct',3.45,-7.18,.34,'OCT')
panel(4.18,-8.55,8.05,-5.95,'MASTER'); led('poly',6.85,-6.25); L('POLY',7.03,-6.25,1.612,.31,al='LEFT')
knob('glide',4.88,-7.22,.34,'GLIDE'); knob('width',5.9,-7.22,.34,'WIDTH'); knob('output',7.2,-7.2,.46,'OUTPUT')
# ---------- foot with keys
foot=prism('foot',[(-9.7,-13.0),(9.7,-13.0),(10.3,-12.4),(10.3,-9.7),(9.7,-9.1),(-9.7,-9.1),(-10.3,-9.7),(-10.3,-12.4)],-1.5,3.2,[B],0)
cut2=prism('cut2',octa(-9.0,-12.62,9.0,-10.12,.25),2.2,5,[D],0); m=foot.modifiers.new('c','BOOLEAN'); m.object=cut2; m.operation='DIFFERENCE'; m.solver='EXACT'; cut2.hide_render=True; cut2.hide_viewport=True; bevel(foot,.22,5)
prism('fd',octa(-8.98,-12.6,8.98,-10.14,.25),2.1,2.21,[BLK],0)
# nameplate: OCR AUDIO, and the license button
FT=3.2; crown(-1.72,-9.62,FT+.05,.78,LG,.05); text('OCR AUDIO',-1.12,-9.63,FT+.05,.66,Fs,LG if 'logo' in SK else A,'LEFT',.05,1.06,.008)
prism('lb',octa(6.35,-9.93,8.95,-9.31,.13),FT-.05,FT+.2,[P,A],.05); L('LICENSE',7.86,-9.62,FT+.21,.36); led('license',6.72,-9.62,FT+.2,.085); rec('button','licensekey',p=(6.35,-9.93,FT+.2),q=(8.95,-9.31,FT+.2))
WK=mat('wk',(.80,.77,.70),0,.22,coat=.6,var=.03) if skin!='warehouse' else mat('wk',(.6,.6,.58),0,.3,coat=.4)
if 'wk' in SK: WK=mat('wk2',SK['wk'],0,.25,coat=.6)
BK=mat('bk',SK.get('bk',(.012,.012,.013) if skin!='porcelain' else SK['knob'][0]),.1,.18,coat=.6)
for i,xw in enumerate((-8.4,-7.5)):
    prism('wh',octa(xw-.32,-12.42,xw+.32,-10.3,.12),2.15,2.4,[P,A],.05)
    w_=lathe('wheel',[(.9,-.2),(.92,-.17),(.92,.17),(.9,.2)],[K],(xw,-11.36,1.95),n=120,rf=lambda t,R,z:1-.02*(.5+.5*cos(60*t))); w_.rotation_euler=(0,pi/2,0)
    rec('wheel','wheel%d'%i,p=(xw-.17,-12.22,2.86),q=(xw+.17,-10.5,2.86))
kx0=-6.75; kw=(8.75-kx0)/22
for i in range(22):
    x=kx0+i*kw; prism('k',[(x+.025,-12.45),(x+kw-.025,-12.45),(x+kw-.025,-10.24),(x+.025,-10.24)],2.2,3.05,[WK],.05,3); rec('white',str(i),p=(x+.03,-12.42,3.05),q=(x+kw-.03,-10.27,3.05))
    if i%7 in(0,1,3,4,5) and i<21: prism('bk',[(x+kw-.2,-11.6),(x+kw+.2,-11.6),(x+kw+.2,-10.24),(x+kw-.2,-10.24)],2.9,3.55,[BK],.07,3); rec('black',str(i),p=(x+kw-.17,-11.55,3.55),q=(x+kw+.17,-10.27,3.55))
# ---------- set
bpy.ops.mesh.primitive_plane_add(size=300,location=(0,0,-1.5)); fl=bpy.context.object; fl.data.materials.append(mat('floor',SK['floor'],0,.5,var=.05,scale=2))
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(1,1,1,1); w.node_tree.nodes['Background'].inputs[1].default_value=SK['world']
if SK.get('env'):      # a striped studio for mirrors to reflect
    n=w.node_tree.nodes; l=w.node_tree.links; tc=n.new('ShaderNodeTexCoord'); sp=n.new('ShaderNodeSeparateXYZ'); l.new(tc.outputs['Generated'],sp.inputs[0]); m=n.new('ShaderNodeMath'); m.operation='MULTIPLY_ADD'; l.new(sp.outputs[1],m.inputs[0]); m.inputs[1].default_value=.5; m.inputs[2].default_value=.5; cr=n.new('ShaderNodeValToRGB'); e=cr.color_ramp
    st=[(0,.05),(.3,.9),(.42,3.2),(.47,.25),(.53,2.6),(.6,.35),(.7,3.6),(.8,.12),(1,1.6)]
    while len(e.elements)<len(st): e.elements.new(.5)
    for el,(q_,v_) in zip(e.elements,st): el.position=q_; el.color=(v_,v_,v_*1.04,1)
    l.new(m.outputs[0],cr.inputs[0]); l.new(cr.outputs[0],n['Background'].inputs[0])
from mathutils import Vector
def area(loc,tgt,sx,sy,p,c=(1,1,1)):
    l_=bpy.data.lights.new('a','AREA'); l_.shape='RECTANGLE'; l_.size=sx; l_.size_y=sy; l_.energy=p; l_.color=c
    o=bpy.data.objects.new('a',l_); col.objects.link(o); o.location=loc; o.rotation_euler=(Vector(tgt)-Vector(loc)).to_track_quat('-Z','Y').to_euler(); o.visible_camera=False
k=SK.get('light',1.5 if skin in('oxblood','verdigris') else .85)
area((-10,20,15),(0,0,1),16,7,9500*k,(1,.96,.9)); area((19,4,12),(0,-1,1),4,20,3600*k,(.9,.95,1)); area((-19,-6,11),(0,-2,1),4,18,3000*k); area((0,-26,24),(0,-3,1),22,7,3800*k)
cam=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',cam); col.objects.link(co); sc.camera=co
co.location=(0,-7.5,58); co.rotation_euler=(Vector((0,-.75,1))-co.location).to_track_quat('-Z','Y').to_euler(); cam.sensor_fit='VERTICAL'; cam.sensor_height=36; cam.lens=36*56.5/26.6; cam.clip_end=500
sc.render.engine='CYCLES'; sc.cycles.device='CPU'; sc.cycles.samples=S; sc.cycles.use_denoising=True; sc.cycles.max_bounces=5; sc.cycles.use_adaptive_sampling=True
sc.render.resolution_x=W; sc.render.resolution_y=int(W*1.2); sc.view_settings.view_transform='AgX'; sc.view_settings.look='AgX - Medium High Contrast'

import json,os
from bpy_extras.object_utils import world_to_camera_view as w2c
bpy.context.view_layer.update(); H=int(W*1.2)
def px(p):
    v=w2c(sc,co,Vector(p)); return [round(v.x*1600,2),round((1-v.y)*1920,2)]
if skin=='oxblood': json.dump([[k,i,{a:(px(b) if isinstance(b,tuple) else b) for a,b in d.items()}] for k,i,d in REC],open(out+'/layout.json','w'))
os.makedirs(out,exist_ok=True); only=sys.argv[5] if len(sys.argv)>5 else 'all'
def shot(path): sc.render.filepath=path; bpy.ops.render.render(write_still=True)
if only=='cover':      # square cover art for an expansion:  make_panel.py <skin> <size> <samples> <out> cover <file name> "FIRST LINE|SECOND LINE"
    name,lines=sys.argv[6],sys.argv[7].split('|'); eye=Vector((0,-8.2,15.5)); aim=Vector((0,3.7,1.6)); co.location=eye; co.rotation_euler=(aim-eye).to_track_quat('-Z','Y').to_euler(); cam.sensor_fit='HORIZONTAL'; cam.sensor_width=36; cam.lens=50; cam.dof.use_dof=True; cam.dof.focus_distance=(aim-eye).length-3.2; cam.dof.aperture_fstop=.35
    q=(aim-eye).to_track_quat('-Z','Y'); right=q@Vector((1,0,0)); up=q@Vector((0,1,0)); ahead=(aim-eye).normalized(); d=(aim-eye).length-5.2; wide=d*36/50
    bpy.context.view_layer.update(); y=-.115 if len(lines)==2 else -.2
    TM={'midas':A,'bubblegum':mat('title',(.75,.01,.2),0,.16)}.get(skin,LG)      # a title must stand out from its board
    for i,t in enumerate(lines):
        o=text(t,0,0,0,1,Fl,TM,'CENTER',.10,1.04,.014); bpy.context.view_layer.update(); k_=min(wide*.84/max(.01,o.dimensions.x),wide*.165/max(.01,o.dimensions.y)); o.scale=(k_,k_,k_); o.rotation_mode='QUATERNION'; o.rotation_quaternion=q; o.location=eye+ahead*d+up*(wide*y)
        y-=.178
    area(tuple(eye+up*7-ahead*1),tuple(eye+ahead*d),9,3,1500*k,(1,.97,.92)); sc.render.resolution_x=W; sc.render.resolution_y=W; shot(f'{out}/{name}.png'); sys.exit()
if only in('all','panel'): shot(f'{out}/{skin}_panel.png')
if only=='panel': sys.exit()
c0=px((cx-2.95,cy+2.95,cz+.4)); c1=px((cx+2.95,cy-2.95,cz+.4)); sc.render.use_border=True; sc.render.use_crop_to_border=True
def border(x0,y0,x1,y1): sc.render.border_min_x=x0/1600; sc.render.border_max_x=x1/1600; sc.render.border_min_y=1-y1/1920; sc.render.border_max_y=1-y0/1920
X0,Y0=int(c0[0]),int(c0[1]); X1,Y1=int(c1[0]),int(c1[1]); border(X0,Y0,X1,Y1)
if skin=='oxblood': json.dump([X0,Y0,X1-X0,Y1-Y0],open(out+'/crownbox.json','w'))
sc.cycles.samples=max(12,S//2)
for f in range(8):
    a=radians(-3.75*f)
    for o,t in CD:
        if isinstance(t,tuple): o.location=(cx+1.77*cos(t[1]+a),cy+1.77*sin(t[1]+a),cz+2.05)
        else: o.rotation_euler=(0,0,t+a)
    shot(f'{out}/{skin}_crown{f}.png')
for o in list(sc.objects):
    if o.type in('MESH','CURVE','FONT'): o.hide_render=True
sc.render.film_transparent=True; sc.render.image_settings.color_mode='RGBA'
boxes={}
for nm,fn_,ctr in(('vcap',lambda:vcap(0,-7.3),(0,-7.3,2.0)),('hcap',lambda:hcap(.4),(.4,-7.85,2.2))):
    obs=fn_(); bpy.context.view_layer.update(); p=px(ctr); hw,hh=(30,24) if nm=='vcap' else (44,48); border(p[0]-hw,p[1]-hh,p[0]+hw,p[1]+hh); shot(f'{out}/{skin}_{nm}.png')
    for o in obs: o.hide_render=True
