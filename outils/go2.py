import sys,subprocess,cv2,numpy as np
from post2 import *
N=2560*1440*3
if sys.argv[1]=="stills":
    ims=[]
    for b,e in zip(bounds,ends):
        i=int(b[1]+(e-b[1])*.65)
        raw=subprocess.run(["./r2",str(i)],capture_output=True).stdout
        ims.append(cv2.resize(proc(raw,i),(270,480)))
    while len(ims)%6: ims.append(np.zeros_like(ims[0]))
    g=np.vstack([np.hstack(ims[i:i+6]) for i in range(0,len(ims),6)])
    for k in range(0,g.shape[0],960):
        cv2.imwrite(f"s{k//960}.jpg",cv2.cvtColor(g[k:k+960],cv2.COLOR_RGB2BGR))
else:
    r=subprocess.Popen(["./r2"],stdout=subprocess.PIPE)
    f=subprocess.Popen("ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 1080x1920 -r 30 -i - -i a2.wav -c:v libx264 -preset veryfast -crf 21 -maxrate 5M -bufsize 10M -pix_fmt yuv420p -c:a aac -b:a 160k -shortest -movflags +faststart Ville_volante_episode_1.mp4".split(),stdin=subprocess.PIPE)
    i=0
    while True:
        b=r.stdout.read(N)
        if len(b)<N:break
        f.stdin.write(proc(b,i).tobytes());i+=1
    f.stdin.close();f.wait();print(i)
