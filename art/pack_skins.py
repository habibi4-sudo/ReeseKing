# Turns the rendered frames in art/out into the files the plug-in uses (assets/skins).   python3 art/pack_skins.py <skin> ...
import os,sys
from PIL import Image
A=os.path.dirname(os.path.abspath(__file__)); O=A+'/out/'; S=A+'/../assets/skins/'; os.makedirs(S,exist_ok=True)
for k in sys.argv[1:]:
    Image.open(O+k+'_panel.png').convert('RGB').save(S+k+'_panel.jpg',quality=90,subsampling=0)
    if not os.path.exists(S+k+'_thumb.jpg'): Image.open(O+k+'_panel.png').convert('RGB').resize((240,288),Image.LANCZOS).save(S+k+'_thumb.jpg',quality=88)      # art/make_thumbs.py replaces it with a picture of the running plug-in
    f=[Image.open(O+f'{k}_crown{i}.png').convert('RGB') for i in range(8)]; w,h=f[0].size; st=Image.new('RGB',(w*8,h)); [st.paste(x,(i*w,0)) for i,x in enumerate(f)]; st.save(S+k+'_crown.jpg',quality=90,subsampling=0)
    for c in ('vcap','hcap'): Image.open(O+f'{k}_{c}.png').save(S+f'{k}_{c}.png')
    print(k,w,h)
