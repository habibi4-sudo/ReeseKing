# The small print on an expansion's cover.   python3 art/cover_text.py <rendered.png> <out.jpg> "2,500 PRESETS"
import sys,os
from PIL import Image,ImageDraw,ImageFont,ImageFilter
H=os.path.dirname(os.path.abspath(__file__)); a,b,t=sys.argv[1:4]; im=Image.open(a).convert('RGB'); W=im.width; k=W/1200
g=Image.new('L',(1,W)); [g.putpixel((0,y),int(225*max(0,(y/W-.80)/.20)**.8)+int(150*max(0,1-y/W/.13))) for y in range(W)]; im.paste((8,7,8),(0,0),g.resize((W,W)))
d=ImageDraw.Draw(im); B=ImageFont.truetype(H+'/../assets/fonts/BarlowSemiCondensed-Bold.ttf',int(46*k)); S=ImageFont.truetype(H+'/../assets/fonts/SairaStencilOne.ttf',int(46*k)); s=ImageFont.truetype(H+'/../assets/fonts/BarlowSemiCondensed-Bold.ttf',int(30*k)); gold=(233,189,114)
m=Image.open(H+'/../assets/ocr_crown_mask.png'); m=(m.getchannel('A') if m.mode in('RGBA','LA') else m.convert('L')); m=m.crop(m.getbbox()); h=int(62*k); m=m.resize((int(m.width*h/m.height),h),Image.LANCZOS); im.paste(Image.new('RGB',m.size,gold),(int(48*k),int(32*k)),m)
d.text((48*k+m.width+18*k,63*k),'OCR AUDIO',font=S,fill=gold,anchor='lm'); d.text((W-48*k,63*k),'EXPANSION',font=B,fill=(246,234,214),anchor='rm')
d.text((48*k,W-58*k),t,font=B,fill=(255,255,255),anchor='lm'); d.text((W-48*k,W-58*k),'FOR THE REESE KING',font=B,fill=gold,anchor='rm'); im.save(b,quality=92)
