import sys,subprocess,numpy as np,cv2
from PIL import Image,ImageDraw,ImageFont
W,H=1080,1920
Y=(255,205,40);Wt=(255,255,255)
import json
J=json.load(open("shots.json"));shots=J["shots"];FPS=30
total=np.load("voice.npy").size/J["sr"]
# scene boundaries in frames; consecutive phrases of one scene are one shot
bounds=[]
for sc,t0,d,txt in shots:
    if not bounds or bounds[-1][0]!=sc: bounds.append([sc,0 if not bounds else round(t0*FPS)])
ends=[b[1] for b in bounds[1:]]+[int(total*FPS)]
open("tl.txt","w").write("".join(f"{b[0]} {e-b[1]}\n" for b,e in zip(bounds,ends)))
cuts=[b[1]/FPS for b in bounds[1:]]
KEY={"vole","riches","mensonge","dessous","chaînes","bascule","noé","ciel","message","partir","garder","lâcher","casser","peur","trois","soupe","froide"}
caps=[]
for sc,t0,d,txt in shots:
    words=txt.replace("«","").replace("»","").split()
    groups=[];g=[]
    for w in words:
        if w in "?!:;" and g: g.append(w)
        else:
            if g and (len(g)>=3 or len(" ".join(g+[w]))>15 or g[-1][-1] in ".,?:"): groups.append(" ".join(g));g=[]
            g.append(w)
    if g: groups.append(" ".join(g))
    speech=d
    pause={0:.45}
    n=sum(len(x)+2 for x in groups);x=t0
    spoken=max(.4,d-.5)
    for i,gr in enumerate(groups):
        dd=spoken*(len(gr)+2)/n
        end=x+dd if i<len(groups)-1 else t0+d-.1
        key=any(k.strip(".,?!:").lower().split("’")[-1].split("'")[-1] in KEY for k in gr.split())
        caps.append((x,end,gr.rstrip(".,"),Y if key else Wt));x+=dd
font=ImageFont.truetype("/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf",112)
def cap(txt,col):
    f_=font
    size=112
    while f_.getlength(txt)>W-90: size-=4;f_=ImageFont.truetype(font.path,size)
    im=Image.new("RGBA",(W,260));d=ImageDraw.Draw(im)
    d.text((W/2,138),txt,font=f_,fill=(0,0,0,110),anchor="mm",stroke_width=12,stroke_fill=(0,0,0,110))
    d.text((W/2,130),txt,font=f_,fill=col,anchor="mm",stroke_width=10,stroke_fill=(20,14,18))
    return np.array(im)
C=[cap(c[2],c[3]) for c in caps]
yy,xx=np.mgrid[0:H,0:W]
vig=np.clip(1.08-0.28*(((xx-W/2)/(W*.75))**2+((yy-H/2)/(H*.65))**2),0,1)
vig=cv2.merge([np.uint8(vig*255)]*3)
rng=np.random.default_rng(1);flakes=rng.random((90,3))
def proc(raw,i):
    t=i/30
    im=cv2.resize(np.frombuffer(raw,np.uint8).reshape(2560,1440,3),(W,H),interpolation=cv2.INTER_AREA)
    s=cv2.resize(im,(270,480),interpolation=cv2.INTER_AREA)
    br=cv2.subtract(s,(170,170,170,0));br=cv2.GaussianBlur(br,(0,0),7)
    im=cv2.add(im,cv2.resize(br,(W,H)))
    im=cv2.multiply(im,vig,scale=1/255)
    ov=np.zeros_like(im)
    for x,y,z in flakes:
        cv2.circle(ov,(int((x*W+t*60*(.5+z))%W),int((y*H+(t*-30*(.4+z)))%H)),int(1+z*3),(70,62,50),-1,cv2.LINE_AA)
    im=cv2.add(im,ov)
    for k,(a,b,_,_) in enumerate(caps):
        if a<=t<b:
            c=C[k];sc=1-.25*max(0,1-(t-a)/.12)
            if sc<1:
                m=cv2.getRotationMatrix2D((W/2,130),0,sc);c=cv2.warpAffine(c,m,(W,260))
            reg=im[1180:1440];al=c[...,3:].astype(np.uint16)
            reg[:]=((c[...,:3]*al+reg*(255-al))//255).astype(np.uint8)
    f=min(1,t/.25)
    for cut in cuts: f=min(f,max(.15,abs(t-cut)/.15))
    if f<1: im=cv2.convertScaleAbs(im,alpha=f)
    return im
