import numpy as np,wave,json
from post2 import bounds,ends,J
sr=44100;v=np.load("voice.npy");assert J["sr"]==sr;N=len(v);t=np.arange(N)/sr;rng=np.random.default_rng(3)
def lp(x,fc):
    X=np.fft.rfft(x);f=np.fft.rfftfreq(len(x),1/sr);return np.fft.irfft(X/(1+(f/fc)**4),len(x))
w=lp(rng.standard_normal(N),600);w/=np.abs(w).max();m=w*.14*(.7+.3*np.sin(t*1.3))
def seg(s,e):
    i,j=max(0,int(s*sr)),min(N,int(e*sr));return slice(i,j),t[i:j]-s
CH={"day":(110,164.8,261.6),"gold":(87.3,174.6,261.6),"low":(73.4,146.8,220),"deck":(55,110,130.8),"night":(65.4,155.6,233.1),"end":(58.3,116.5,138.6)}
MOOD=["day","day","gold","gold","gold","low","low","deck","end","deck","deck","deck","deck","night","night","night","end","deck","end","end","end","low"]
for (sc,b),e in zip(bounds,ends):
    s,e=b/30,e/30;sl,u=seg(s,e+.3);L=e+.3-s
    env=np.clip(u/.4,0,1)*np.clip((L-u)/.4,0,1)
    for f in CH[MOOD[sc]]:
        m[sl]+=.045*env*(np.sin(2*np.pi*f*u)+.4*np.sin(2*np.pi*f*2.003*u)+.2*np.sin(2*np.pi*f*3*u))
def hit(at,f,a,dec,noise=0):
    sl,u=seg(at,at+6/dec)
    m[sl]+=a*(np.sin(2*np.pi*f*u)+noise*rng.standard_normal(len(u)))*np.exp(-u*dec)*np.clip(u/.003,0,1)
start={sc:b/30 for sc,b in bounds};end={b[0]:e/30 for b,e in zip(bounds,ends)}
for sc,b in bounds: hit(b/30,55,.22,4)
for sc in (7,9,10,11,12,17,18):
    for k in np.arange(start[sc],end[sc],.98): hit(k,48,.3,9);hit(k+.03,1230,.03,14)
c=start[19]+.25
for f,a in ((420,.3),(1130,.22),(2710,.14),(3950,.1)):hit(c,f,a,4)
hit(c,40,.9,2,.25)
r=lp(rng.standard_normal(N),120);r/=np.abs(r).max()
m+=r*.6*np.clip((t-start[19]-.6)/.5,0,1)*np.clip((end[20]+1-t)/1,0,1)
# duck the bed under the voice
e=np.sqrt(np.maximum(lp(v*v,6),0));d=1-.55*np.clip(e/.08,0,1)
x=np.tanh((v*.95+m*d*.8)*1.05)*.93
x*=np.clip((N/sr-t)/.6,0,1)
f=wave.open("a2.wav","wb");f.setnchannels(1);f.setsampwidth(2);f.setframerate(sr);f.writeframes((x*32767).astype(np.int16).tobytes());f.close()
