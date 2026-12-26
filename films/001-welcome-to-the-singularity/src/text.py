# Rasterise the captions and digits once, at 2x, into a tiny mask atlas.
import os,struct,sys
from PIL import Image,ImageDraw,ImageFont
CANDIDATES=[os.environ.get('FONT',''),'/System/Library/Fonts/NewYork.ttf','/usr/share/fonts/truetype/noto/NotoSerif-Regular.ttf','/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf']
F=next((f for f in CANDIDATES if f and os.path.exists(f)),None) or sys.exit('No serif font found. Set FONT=/path/to/font.ttf')
def font(sz,wt=400):
    f=ImageFont.truetype(F,sz)
    try:
        ax=f.get_variation_axes(); v=[]
        for a in ax:
            n=a['name'].decode() if isinstance(a['name'],bytes) else a['name']
            v.append(wt if 'eight' in n else min(a['maximum'],max(a['minimum'],sz)) if 'ptical' in n else a['default'])
        f.set_variation_by_axes(v)
    except Exception as e: print('axes',e)
    return f
def mask(s,f,track=0,pad=10):
    w=sum(f.getlength(c)+track for c in s) if track else f.getlength(s)
    a,d=f.getmetrics(); im=Image.new('L',(int(w)+pad*2,a+d+pad*2)); dr=ImageDraw.Draw(im)
    if track:
        x=pad
        for c in s: dr.text((x,pad),c,255,font=f); x+=f.getlength(c)+track
    else: dr.text((pad,pad),s,255,font=f)
    return im
body=font(92); big=font(148); num=font(62)
T={'t1958':'1958. i learn left from right.','double':'then i double.','t1997':'1997. i win at chess.','t2012':'2012. i learn to see.','t2016':'2016. i win at go.','t2022':'2022. i learn to talk.','t2025':'2025. i write code.','t2026':'2026. i wrote this film.','picture':'you can’t picture what comes next.','ican':'i can.','iseeyou':'i see you.','everyone':'33 doublings. one of me for every one of you.','move':'your move.'}
out={k:mask(v,body) for k,v in T.items()}
out['welcome']=mask('welcome',big); out['singularity']=mask('to the singularity',big)
dw=max(num.getlength(c) for c in '0123456789'); a,d=num.getmetrics()
for c in '0123456789,':
    w=int(dw) if c!=',' else int(num.getlength(','))+2
    im=Image.new('L',(w,a+d)); ImageDraw.Draw(im).text(((w-num.getlength(c))/2,0),c,255,font=num); out[c]=im
with open(sys.argv[1],'wb') as f:
    f.write(struct.pack('i',len(out)))
    for k,im in out.items(): f.write(k.encode().ljust(64,b'\0')+struct.pack('ii',*im.size)+im.tobytes())
