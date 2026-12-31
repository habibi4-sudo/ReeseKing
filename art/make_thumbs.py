# Skin picker thumbnails from the screenshots "ReeseKing_Test <folder> --shots" takes.   python3 art/make_thumbs.py <folder>
import sys,os,glob
from PIL import Image
S=os.path.dirname(os.path.abspath(__file__))+'/../assets/skins/'
for f in glob.glob(S+'*_panel.jpg'):
    k=os.path.basename(f)[:-10]; p=sys.argv[1]+'/'+k.capitalize()+'.png'
    if os.path.exists(p): im=Image.open(p).convert('RGB'); w,h=im.size; im.crop((int(w*.01),int(h*.03),int(w*.99),int(h*.98))).resize((248,288),Image.LANCZOS).save(S+k+'_thumb.jpg',quality=88)
