import numpy as np,wave,json
from piper import PiperVoice,SynthesisConfig
d="/tmp/voice_dl/vits-piper-fr_FR-tom-medium/"
v=PiperVoice.load(d+"fr_FR-tom-medium.onnx",config_path=d+"fr_FR-tom-medium.onnx.json")
# (scene, phrase, pause after)
L=[(0,"La dernière ville du monde vole.",.45),
(1,"Personne ne se souvient du jour où la terre a disparu sous les nuages.",.6),
(2,"En haut vivent les riches.",.3),
(3,"Ils ont le soleil, des jardins, des piscines et des tours dorées.",.3),
(4,"Ils disent que la ville flotte toute seule.",.55),
(5,"C'est un mensonge.",.65),
(6,"En dessous, dans le noir, il y a ceux qui la retiennent.",.35),
(7,"Jour et nuit, ils tirent sur quatre chaînes géantes.",.3),
(8,"Si une seule lâche, la ville bascule.",.6),
(9,"Noé a douze ans.",.3),
(10,"Il tient la chaîne depuis qu'il sait marcher.",.3),
(11,"Il n'a jamais vu le ciel.",.4),
(12,"Chaque soir, on lui donne une soupe froide et trois heures de sommeil.",.6),
(13,"Mais hier, il a trouvé un message gravé sur un maillon.",.35),
(14,"La ville n'a pas besoin de chaînes pour voler.",.3),
(15,"Les chaînes l'empêchent de partir.",.7),
(15,"Partir où ?",.35),
(16,"Et qui a intérêt à la garder ici ?",.65),
(17,"Ce soir, Noé a pris une décision.",.35),
(18,"Il va lâcher.",.8),
(19,"Un bruit sec. La première chaîne vient de casser.",.45),
(20,"Et là-haut, pour la première fois, les riches ont peur.",.6),
(21,"Il en reste trois.",1.6)]
def run(scale=None):
    out=[];caps=[];shots=[];t=.25;sr=44100
    out.append(np.zeros(int(sr*.25)))
    for sc,txt,p in L:
        c=list(v.synthesize(txt,SynthesisConfig(length_scale=1.08)));sr=c[0].sample_rate;x=np.concatenate([k.audio_float_array for k in c])
        nz=np.where(np.abs(x)>.01)[0];x=x[max(0,nz[0]-600):nz[-1]+2500]
        dur=len(x)/sr
        out+= [x,np.zeros(int(sr*p))]
        shots.append([sc,t,dur+p,txt]);t+=len(x)/sr+int(sr*p)/sr
    return np.concatenate(out),sr,shots
x,sr,shots=run()
x=x/np.abs(x).max()*.95
np.save("voice.npy",x);json.dump({"sr":sr,"shots":shots},open("shots.json","w"),ensure_ascii=False)
print(sr,len(x)/sr)
