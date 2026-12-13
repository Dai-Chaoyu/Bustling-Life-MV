"""Time-warp MIDI attacks to WAV, preserving rubato and the performed ritardando."""
from pathlib import Path
from collections import defaultdict
import csv, hashlib, mido
import numpy as np
from scipy import signal
from scipy.ndimage import gaussian_filter1d
import soundfile as sf

folder = Path(__file__).resolve().parent
path = folder.parent.parent/"music"/"bustling-life-piano.mid"
assert hashlib.sha256(path.read_bytes()).hexdigest()=="c447137a6c8b1ff21feab1447f35d752b6b44b6b524eedd660d95b942457a7f8"
mid = mido.MidiFile(path)
tempo, tick, t = 500000, 0, 0.
groups = defaultdict(list)
for msg in mido.merge_tracks(mid.tracks):
    tick += msg.time
    t += mido.tick2second(msg.time, mid.ticks_per_beat, tempo)
    if msg.type=="set_tempo":
        tempo=msg.tempo
    if msg.type=="note_on" and msg.velocity:
        groups[(t,tick)].append((msg.note, msg.velocity))
assert len(groups)==2134 and sum(map(len,groups.values()))==3930
data, sr=sf.read(folder.parent/"烟火闹 Piano Ver. V3.2.0.wav",dtype="float32")
x=signal.resample_poly(data.mean(axis=1),1,8)
del data
fps=120
# Score matching uses onset energy in the key's frequency band and
# spectral flux independently. Time candidates span +/- 6 seconds.
freq,_,A=signal.stft(x,12000,nperseg=1536,noverlap=1436)
A=np.abs(A)
flux=np.maximum(0,np.diff(np.log1p(3000*A[:500]),axis=1,prepend=0)).mean(axis=0)
flux=gaussian_filter1d(np.clip(flux/.12,0,1.4),.88)
flux=np.roll(flux,3)
keys=np.arange(128)
hz=440*2**((keys-69)/12)
K=np.exp(-.5*((freq[None,:]-hz[:,None])/np.maximum(6,.017*hz[:,None]))**2)
K/=np.maximum(K.sum(axis=1,keepdims=True),1e-8)
spectrum=(K.astype(np.float32)@A)
delta=np.maximum(0,spectrum-np.roll(spectrum,8,axis=1))
delta=np.log1p(np.roll(delta,-4,axis=1)*2000)
delta=gaussian_filter1d(delta,1.15,axis=1)
delta/=np.maximum(.2,np.percentile(delta,99.7,axis=1,keepdims=True))
delta=delta.clip(0,1.3)
del spectrum,A
time=np.array([t for t,q in groups])
q=np.array([tick/mid.ticks_per_beat for t,tick in groups])
nominal=np.rint(fps*time).astype(int)
offset=np.arange(-720,721)
score=np.zeros(len(offset))
route=np.zeros((len(q),len(offset)),np.int16)
col=np.arange(len(offset))
# The recording separates the hands in the opening. The cadenzas contain
# extra pauses. Key these landmarks to the observed attacks, not a BPM grid.
anchors={0:1.14167, 1:2.10, 236:106.675, 300:135.25833,
         428:196.43333, 429:196.925, 430:197.44167, 431:198.81667,
         432:200.00833, 464:215.08333, 631:291.08333, 632:292.33333}
for i,ns in enumerate(groups.values()):
    pos=nominal[i]+offset
    valid=(pos>=0)&(pos<len(flux))
    pos=pos.clip(0,len(flux)-1)
    a,v=np.array(ns).T
    weight=(v/80.)**1.5
    strength=np.average(delta[a[:,None],pos],axis=0,weights=weight)
    measure=(1.8*strength+flux[pos])*(np.mean(weight)**.4)*(1+.1*min(4,len(ns)-1))
    if i:
        n=nominal[i]-nominal[i-1]
        dur=max(1,120*(time[i]-time[i-1]))
        width=min(300,int(1+(4 if q[i]<2 or 428<=q[i]<=432 or q[i]>=630 else .85)*dur))
        # A quadratic tempo prior, more flexible at entrance, rubato and coda.
        flex=.13 if 28<=q[i]<=294 or 464<q[i]<=585 else .29
        if q[i]>=625 or q[i]<17: flex=.42
        s=.42+dur*(1.2 if q[i]<2 or 428<=q[i]<=432 or q[i]>=630 else flex)
        steps=np.arange(-min(n,width),width+1)
        buf=np.pad(score,(width,width),constant_values=-1.e10)
        win=np.lib.stride_tricks.sliding_window_view(buf,len(score))[width-steps]
        obj=win-.50*((steps+n-dur)[:,None]/s)**2
        best=np.argmax(obj,axis=0)
        score=obj[best,col]
        route[i]=steps[best]
    score+=measure
    score[~valid]=-1.e8
    if q[i] in anchors:
        score[pos!=round(fps*anchors[q[i]])]=-1.e8
j=np.argmax(score)
fit=np.zeros(len(q),int)
for i in range(len(q)-1,-1,-1):
    fit[i]=nominal[i]+offset[j]
    j-=route[i,j]
assert np.all(np.diff(fit)>=0) and fit[-1]<35570
assert all(fit[np.where(q==beat)[0][0]]==round(fps*seconds) for beat,seconds in anchors.items())
assert np.max(np.abs(fit[(q>=464)&(q<=584)]/fps-time[(q>=464)&(q<=584)]-.737))<.055
with (folder.parent/"checks"/"midi-alignment.csv").open("w",encoding="utf-8-sig",newline="") as out:
    rows=csv.writer(out)
    rows.writerow(["小节","累计四分音符","MIDI秒","录音秒","120fps帧号","音高与力度"])
    for i,ns in enumerate(groups.values()):
        rows.writerow([int(q[i]//4)+1,f"{q[i]:.5f}",f"{time[i]:.5f}",f"{fit[i]/fps:.5f}",fit[i]," ".join(f"{p}/{v}" for p,v in ns)])
with (folder.parent/"cache"/"attacks.txt").open("w") as out:
    for i,ns in enumerate(groups.values()):
        print(fit[i],int(round(q[i]*480)),min(p for p,v in ns),max(p for p,v in ns),max(v for p,v in ns),len(ns),file=out)
for i in np.flatnonzero(q%4==0):
    print(f"bar{q[i]/4+1:3.0f} q{q[i]:3.0f} {time[i]:7.3f}s > {fit[i]/fps:8.4f}s  {fit[i]/fps-time[i]:+6.3f} f{fit[i]:5d}")
