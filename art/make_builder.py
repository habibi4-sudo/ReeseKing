# Draws the Builder and installer artwork: hammered black metal, oxblood, worn gold, the OCR crown.   python3 art/make_builder.py
import numpy as np, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); B=R+'/assets/builder/'; W=R+'/installer/windows/'; rng=np.random.default_rng(7)
def noise(h,w,s):
    a=Image.fromarray((rng.random((max(2,h//s+2),max(2,w//s+2)))*255).astype('uint8')).resize((w,h),Image.BICUBIC); return np.asarray(a,float)/255-.5
def metal(w,h,c,rough=1.0):
    n=sum(noise(h,w,s)*k for s,k in((3,.35),(7,.8),(17,.7),(60,.6))); gy,gx=np.gradient(n); lit=(-gx-gy)*2.4*rough+n*.18
    a=np.array(c,float)[None,None]*(1+lit[...,None]*1.6)+lit[...,None]*26; return Image.fromarray(np.clip(a,0,255).astype('uint8'))
def bar(im,y,h=3):
    d=ImageDraw.Draw(im); 
    for i,c in enumerate(((255,225,160),(206,150,66),(96,62,22))[:h]): d.line((0,y+i,im.width,y+i),fill=c)
F=lambda s:ImageFont.truetype(R+'/assets/fonts/SairaStencilOne.ttf',s); L=lambda s:ImageFont.truetype(R+'/assets/fonts/BarlowSemiCondensed-Bold.ttf',s)
mask=Image.open(R+'/assets/ocr_crown_mask.png'); mask=mask.split()[-1] if mask.mode in('RGBA','LA') else mask.convert('L'); mask=mask.crop(mask.getbbox())
def gold(size,m):
    g=np.linspace(0,1,size[1])[:,None,None]; a=np.array((255,222,150))*(1-g)+np.array((150,92,30))*g; a=np.repeat(a,size[0],1); return Image.fromarray(a.astype('uint8'))
def stamp(im,m,xy,glow=10):
    x,y=xy; full=Image.new('L',im.size,0); full.paste(m,(x,y)); im.paste((255,40,18),(0,0),full.filter(ImageFilter.GaussianBlur(glow)).point(lambda v:min(255,int(v*1.1)))); sh=Image.new('L',im.size,0); sh.paste(m,(x+2,y+3)); im.paste((0,0,0),(0,0),sh); im.paste(gold(m.size,m),(x,y),m)
def words(im,t,f,xy,anchor='la',glow=None,col=None):
    m=Image.new('L',im.size,0); ImageDraw.Draw(m).text(xy,t,font=f,fill=255,anchor=anchor)
    if glow: im.paste(glow,(0,0),m.filter(ImageFilter.GaussianBlur(6)))
    if col: im.paste(col,(0,0),m)
    else: b=m.getbbox(); g=Image.new('RGB',im.size); g.paste(gold((im.width,b[3]-b[1]),m),(0,b[1])); im.paste(g,(0,0),m)
h=metal(1700,92,(24,23,24)); red=metal(1700,92,(92,14,18),.8); m=Image.new('L',h.size,0); ImageDraw.Draw(m).polygon([(560,0),(1700,0),(1700,92),(520,92)],fill=255); h.paste(red,(0,0),m); ImageDraw.Draw(h).line((560,0,520,92),fill=(206,150,66),width=4)
stamp(h,mask.resize((74,int(74*mask.height/mask.width))),(22,14),7); words(h,'THE REESE KING',F(40),(112,8)); words(h,'OCR AUDIO   BUILDER',L(17),(114,59),col=(255,96,66)); h.save(B+'header.jpg',quality=93)
metal(1200,900,(19,18,19)).save(B+'back.jpg',quality=88); metal(720,1100,(30,27,28)).save(B+'card.jpg',quality=88)
k=Image.new('RGB',(640,180)); [k.paste(metal(640,60,c),(0,60*i)) for i,c in enumerate(((44,41,41),(120,20,22),(70,42,16)))]; k.save(B+'keys.jpg',quality=92)
for n,s in(('wizard_large_2x',2),('wizard_large',1)):
    w,hh=164*s,314*s; im=metal(w,hh,(22,21,22)); im.paste(metal(w-16*s,hh-16*s,(88,13,17),.8),(8*s,8*s)); ImageDraw.Draw(im).rectangle((8*s,8*s,w-8*s,hh-8*s),outline=(206,150,66),width=max(1,s)); c=mask.resize((104*s,int(104*s*mask.height/mask.width))); stamp(im,c,((w-c.width)//2,48*s),8*s); words(im,'OCR AUDIO',F(20*s),(w//2,200*s),'mm'); words(im,'THE REESE KING',F(15*s),(w//2,228*s),'mm',col=(255,226,190)); words(im,'REESE BASS SYNTHESIZER',L(9*s),(w//2,252*s),'mm',col=(255,140,110)); im.save(W+n+'.bmp')
for n,s in(('wizard_small_2x',110),('wizard_small',55)): im=metal(s,s,(74,12,15),.8); c=mask.resize((int(s*.7),int(s*.7*mask.height/mask.width))); stamp(im,c,((s-c.width)//2,(s-c.height)//2),s//16); im.save(W+n+'.bmp')
