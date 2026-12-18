from pathlib import Path
import csv, json, re
from bisect import bisect_right
D = Path(__file__).resolve().parent
ROOT = D.parents[1]
OUT = D/"build"
AUDIT = D/"audit"
PRJ = ROOT/"production"
CHECK = PRJ/"checks"
STORY = "storyline"
BOARD = "storyboard"
BOOK  = "storyboard-book"
FPS = 120
END = 35570
ink="162F43"
blue="225B70"
muted="53697A"
red="AB3C29"
sand="A27033"
pale="F7F4ED"
frameidx=json.loads((D/"frame-index.json").read_text(encoding="utf-8"))
acts=json.loads((D/"story.json").read_text(encoding="utf-8"))
colors=[red,"96512C",blue,"245269","984023","9E352B","285265"]
keyframes=frameidx["sel"]

def shotimage(s,small=False):
    return D/"thumbs"/f"s{s:03d}.jpg" if small else still(keyframes[s-1])

def still(f):
    return D/"frames"/("f25809.jpg" if f==25809 else f"s{frameidx['frames'].index(f)+1:03d}.jpg")

def tc(f):
    ms=round(f*1000/FPS)
    return f"{ms//60000:02d}:{(ms//1000)%60:02d}.{ms%1000:03d}"

def secs(f):
    return f"{f/FPS:.3f}"

def read_table(file,delimiter=","):
    with file.open(encoding="utf-8-sig",newline="") as fp:
        return list(csv.reader(fp,delimiter=delimiter))

def note(n):
    key=int(n)
    return "C C♯ D D♯ E F F♯ G G♯ A A♯ B".split()[key%12]+str(key//12-1)

def beat(q):
    value=float(q)%4+1
    return f"{value:g}"

midi=read_table(CHECK/"midi-alignment.csv")[1:]
ons=[int(x[4]) for x in midi]
assert len(ons)==2134 and ons==sorted(ons)
source=read_table(CHECK/"shots.csv")[1:]
action=read_table(D/"shot-actions.tsv","\t")
shots=[]
assert len(source)==len(action)==len(keyframes)==63
timeline=(PRJ/'src'/'timeline.h').read_text(encoding='utf-8')
raw=re.findall(r'^\s*\{(\d+),([A-Za-z]+),"([^\"]+)",\{([^}]+)\},\{([^}]+)\}',timeline,re.M)
assert len(raw)==64 and int(raw[-1][0])==END
for k,a in enumerate(acts,1):
    a["i"]=k
    a["lo"]=int(source[a["a"]-1][3])
    a["hi"]=int(source[a["b"]-1][3])+int(source[a["b"]-1][4])
    a["range"]=f'{a["a"]:02d}–{a["b"]:02d}'
    a["time"]=tc(a["lo"])+" – "+tc(a["hi"])
    a["color"]=colors[k-1]
assert sum(a["hi"]-a["lo"] for a in acts)==END
assert [i for a in acts for i in range(a["a"],a["b"]+1)]==list(range(1,64))
for ix,(row,extra) in enumerate(zip(source,action)):
    sn,ts,te,start,dur,title,scale,motion,desc,trans,plate=row
    _,place,actiontext,edit,music,palette=extra
    i,n,total=int(sn),int(start),int(dur)
    end=n+total
    assert int(extra[0])==i==ix+1 and tc(n)==ts and tc(end)==te
    assert int(raw[ix][0])==n and int(raw[ix+1][0])==end and raw[ix][2]+".png"==plate
    assert (PRJ/"assets"/plate).exists() and shotimage(i).exists() and shotimage(i,True).exists()
    assert n<=keyframes[ix]<end and keyframes[ix]%2==0
    this_act=next(a for a in acts if a["a"]<=i<=a["b"])
    subset=[m for m in midi if n<=int(m[4])<end]
    bar1,bar2=int(subset[0][0]),int(subset[-1][0])
    bars=str(bar1) if bar1==bar2 else f"{bar1}–{bar2}"
    onset=int(subset[0][4])
    mbeat=beat(subset[0][1])
    pos=f"{bar1} / {mbeat}"
    cut=trans.replace("切入","硬切")
    if i==49:motion="从江面轻轻上摇，跟住上升的金点"
    if i==4:motion="沿行笔方向轻移，笔锋离纸"
    if i==43:motion="从风车拉开，露出孩子与民警"
    if i==25:motion="推近母子，民警留在景深里"
    if i==30:motion="推近眼睛，再移焦至纸面"
    if i==58:motion="拉至全城，让开左右两侧的花火"
    if i==46:motion="略拉，双手仍在画面中部"
    if i==51:motion="循屋檐向上推近"
    if i==12:motion="从鼓面拉开，露出鼓钉"
    if i==18:motion="从桌心缓拉，露出四人"
    if i==21:motion="从饭盒移焦至走廊背影"
    if i==20:motion="拉开，焦点从青花碗移到椅背"
    shots.append(dict(i=i,name=title,ts=ts,te=te,n=n,end=end,dur=total,sec=secs(total),
        shot=f"{i:02d}",scale=scale,move=motion,cut=cut,art=plate,loc=place,body=actiontext,
        edit=edit,rhythm=music,pal=palette,rep=keyframes[ix],act=this_act,bar=bars,beat=pos,
        lead=onset-n,at=onset,firstbar=bar1,lastbar=bar2))
starts=[s["n"] for s in shots]
events=[]
for row in read_table(D/"music-cues.tsv","\t"):
    f=int(row[0])
    i=bisect_right(starts,f)
    match=[m for m in midi if int(m[4])==f]
    assert len(match)==1,(row,match)
    bar,q,mt,wt,fr,notes=match[0]
    ns=sorted((int(p.split('/')[0]),int(p.split('/')[1])) for p in notes.split())
    events.append(dict(f=f,shot=i,bar=int(bar),pos=float(beat(q)),seconds=f/FPS,tc=tc(f),name=row[1],
        action=row[2],comment=row[3],midi=float(mt),inshot=f-shots[i-1]['n'],
        notes="  ".join(note(n) for n,_ in ns),velocity="  ".join(str(v) for _,v in ns)))
assert len(events)==36 and [e["f"] for e in events if e["shot"]==49]==[25756,25810,25916]
assert shots[48]["n"]+54==25810 and 25916-25810==106
assert all(s['lead']==0 or s['i'] in (1,2,40) for s in shots)
assert events[-1]["f"]==35080 and events[-1]["notes"]=="D3"
if __name__=="__main__":
    print(ROOT)
    print("Validated",len(acts),"sections",len(shots),"shots",len(events),"music sync points")
    print([(a['range'],a['time']) for a in acts])
    print([e for e in events if e['f']==25810])
    print([s["name"] for s in shots if s["lead"]>0])
