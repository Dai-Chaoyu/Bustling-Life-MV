from model import *
import fitz
from functools import lru_cache
import math
from itertools import groupby
origin=fitz.open(D/'preview'/(STORY+'.pdf'))
assert len(origin)==8
W,H=origin[0].rect.width,origin[0].rect.height
L,R=50.5,W-50.5
U=R-L
script=fitz.open()
fonts={'ser':str(Path.home()/'Library/Fonts/NotoSerifSC-SemiBold.ttf'),
       'cin':'/Library/Fonts/Crimson-Bold.otf',
       'reg':'/Library/Fonts/RODE Noto Sans CJK SC R.otf',
       'bold':'/Library/Fonts/RODE Noto Sans CJK SC B.otf'}
faces={k:fitz.Font(fontfile=v) for k,v in fonts.items()}
faces['helv']=fitz.Font('helv')
faces['hebo']=fitz.Font('hebo')
images={}
links=[]
chars={name:set() for name in fonts}
@lru_cache(None)
def col(h):
    return tuple(q/255 for q in bytes.fromhex(h))
@lru_cache(12288)
def width(s,sz,t):
    return faces[t].text_length(s,fontsize=sz)
def label(x,y,s,sz=10,clr=ink,font='reg',w=None,right=False,mid=False,limit=0):
    s=str(s)
    if limit:
        while width(s,sz,font)>limit-.25 and sz>=8:
            sz=round(sz-.05,2)
        w=limit
    val=width(s,sz,font)
    if right:x-=val
    if mid:x-=val/2
    if w is not None:assert val<w+.3, (page.number,s,val,w)
    assert x>=L-.25 and x+val<=R+.35 and y<822,(s,x,val,y)
    if font in fonts:
        chars[font].update(s)
        assert all(faces[font].has_glyph(ord(k)) for k in s), (font,s)
    page.insert_text((x,y),s,fontsize=sz,fontname=font,color=col(clr))
    return x+val
def rule(y,c="D4DCDE",weight=.52,x0=L,x1=R):
    page.draw_line((x0,y),(x1,y),color=col(c),width=weight)
def attach(rect,target,top=0):
    links.append((page.number+8,rect,target,top))
def pic(x,y,wide,f):
    fn=str(still(f))
    high=wide*3/7
    box=fitz.Rect(x,y,x+wide,y+high)
    images[f]=page.insert_image(box,filename=fn,xref=images.get(f,0))
    return box

def twolines(x,y,s,w,size=10.4,color=ink,face='reg'):
    if width(s,size,face)<=w:
        label(x,y,s,size,color,face,w)
        return
    choices=[]
    for k in range(1,len(s)):
        a,b=s[:k].rstrip(),s[k:].lstrip()
        if not b or b[0] in '。！？；，、）】》”…．.,：' or a[-1] in '（【《“第':
            continue
        if re.search(r'[\d.:]$',a) and re.match(r'[\d.:]',b):continue
        a1=width(a,size,face)
        b1=width(b,size,face)
        if max(a1,b1)<=w:
            cost=abs(a1-w*.88)+max(0,b1-a1)*.28
            if a[-1] in '。，、':cost-=w*.17
            if a[-1]=='。':cost-=w*.10
            if b1<4*size: cost+=w*.2
            choices.append((cost,k))
    assert choices,(s,size,w)
    k=min(choices)[1]
    label(x,y,s[:k].rstrip(),size,color,face,w)
    label(x,y+15.4,s[k:].lstrip(),size,color,face,w)

def page_frame(pg,running='分镜稿'):
    global page
    page=script.new_page(width=W,height=H)
    for tag,fp in fonts.items():page.insert_font(fontname=tag,fontfile=fp)
    label(L,37,'烟火闹',9.3,ink,'ser')
    label(L+37,37,'/    BUSTLING LIFE',8.6,sand,'cin')
    label(R,36.8,'钢琴独奏曲   ·   '+running,8.4,muted,right=True)
    rule(45,'D0C7B7',.6)
    rule(800.4,'D0C7B7',.6)
    label(L,814.5,'P I A N O    /    V 3 . 2 . 0',7.5,muted,'hebo')
    label(R-29,814.5,'分镜稿',8.2,muted,right=True)
    label(R-17,814.5,'/',8.2,muted,'helv',right=True)
    label(R-1,814.5,str(pg),10.8,ink,'cin',right=True)
    attach((L-1,20,L+158,46),0)
    attach((R-100,802,R+2,822),9 if pg==9 else 8)

def focus():
    page_frame(9,'分镜稿')
    label(L,68,'分镜特写',10.1,red,'bold')
    label(L+57,68,'/     CUE   49',8.5,sand,'hebo')
    label(R,68,'镜 49     ·     03:34.633 – 03:42.200',9.1,muted,right=True)
    label(L,103,'第一朵烟花，在哪一拍开？',22.9,ink,'ser')
    label(L,129,'战士抬起眼睛。镜头已经到了江面，天空还空着。把这一拍等完，金光才随着强音升起。',11.4,ink,'reg',U)
    phase=[('空江入镜','03:34.633','第 116 小节  ·  第 4 拍','F25756',blue),
           ('第一点光升起','03:35.083','第 117 小节  ·  第 1 拍','F25810',red),
           ('第一朵绽放','03:35.967','第 117 小节  ·  第 3 拍','F25916',red)]
    lens=[0,168,338,U]
    for j,(a,b,c,d,k) in enumerate(phase):
        x=L+lens[j]
        rule(148,k,1.25,x,L+lens[j+1]-(12 if j<2 else 0))
        label(x,167,a,10.1,k,'bold')
        label(x,188,b,15.4,ink,'hebo')
        label(x+83,187.5,d,8.6,muted,'helv')
        label(x,204,c,8.6,muted)
    data=[(25809,'起升前一帧，只有岸灯。'),(25810,'强音落下，山口亮起金点。'),
          (25856,'尾迹离开山脊，向上延伸。'),(25916,'第三拍，金光从中心迸开。'),
          (25954,'金色花丝向四周展开。'),(25976,'花冠成形，两侧再起新光。')]
    w=(U-14)/2
    for j,(f,cap) in enumerate(data):
        x=L+(j%2)*(w+14)
        y=225+(j//2)*139
        pic(x,y,w,f)
        label(x,y+119.7,tc(f),9,ink,'hebo')
        label(x+51.6,y+119.7,'F'+str(f),7.9,red if f in (25810,25916) else muted,'hebo')
        label(x+89,y+119.7,cap,9.6,ink,'reg',w-89)
        attach((x,y,x+w,y+126),25)
    rule(644,'B8C8CC')
    label(L,668,'等一拍，再给两拍。',13.6,red,'ser')
    label(L,690,'从入镜到起升留了 54 帧，正好 0.450 秒。从起升到绽放又过了 106 帧，约 0.883 秒。',10.35,ink,w=U)
    label(L,710,'第 117 小节首拍在 MIDI 中是 03:34.346。按录音回看，请定位到成片的 03:35.083。',10.35,ink,w=U)
    rule(731,'D4DCDE')
    label(L,754,'读图',9.6,blue,'bold')
    label(L+36,754,'后文每页三镜，按成片顺序排列。时间显示到毫秒，帧号按 120 fps 从零起算。',9.25,muted,w=U-36)
    label(L+36,773,'点按章名回看故事，点按本页画面跳到第 49 镜。书签可以直接定位全部镜头。',9.25,muted,w=U-36)
focus()

def heading(sh):
    x=L
    for j,(num,_) in enumerate(groupby(sh,key=lambda s:s['act']['i'])):
        act=acts[num-1]
        if j:x=label(x+13,78,'/',11,'9C8668','reg')+11
        x0=x
        x=label(x,78,str(num).zfill(2),14,act['color'],'cin')
        x=label(x+7,78,act['title'],16.2,ink,'ser')
        attach((x0,57,x+3,84),num)
    label(R,78,f'镜  {sh[0]["shot"]} – {sh[-1]["shot"]}    /    63',9.6,muted,'bold',right=True)
    rule(94,'9EB3BA',.9)

def shotstrip(s,y):
    clr=s['act']['color']
    leftw=245
    tx=L+leftw+16.5
    tw=R-tx
    label(L,y+22,s['shot'],20.5,clr,'cin')
    end=label(L+33,y+22,s['name'],13.8,ink,'ser')
    label(end+11.5,y+21.5,s['loc'],8.8,muted,'reg',L+leftw-end-12)
    label(tx,y+21.6,s["ts"]+'   –   '+s["te"],10.35,ink,'bold')
    label(R,y+21.6,s["sec"]+' 秒',9.45,muted,'reg',right=True)
    rect=pic(L,y+36.5,leftw,s['rep'])
    if s["i"]==49:attach(rect,8)
    label(L,y+161,'镜头',8.75,clr,'bold')
    caption=s['scale']+'   /   '+s['move']
    label(L+29,y+161,caption,9.45,ink,'reg',limit=leftw-29)
    label(L,y+180.5,'转入',8.75,clr,'bold')
    label(L+29,y+180.5,s["cut"],9.4,ink,'reg',111)
    label(L+146,y+180.5,'小节',8.75,clr,'bold')
    label(L+175,y+180.5,s['bar'],9.45,ink,'reg',leftw-175)
    label(L,y+200,'光色',8.75,clr,'bold')
    label(L+29,y+200,s['pal'],9.4,ink,'reg',109)
    label(L+146,y+200,'取样',8.75,clr,'bold')
    label(L+175,y+200,'F'+str(s['rep']),9.5,muted,'helv',leftw-175)
    for lab,field,dy in [('画面','body',44.5),('剪辑','edit',105.5),('琴声','rhythm',166.5)]:
        label(tx,y+dy,lab,8.9,clr,'bold')
        twolines(tx,y+dy+17.2,s[field],tw,10.4,ink if field!="rhythm" else blue)
    if s['i']%3:rule(y+219)

top=lambda idx:97+(idx-1)%3*229
page_num=lambda idx:10+(idx-1)//3
for k in range(21):
    group=shots[3*k:3*k+3]
    page_frame(10+k)
    heading(group)
    for s in group:shotstrip(s,top(s['i']))

assert len(images)==68
print("Board",len(script),"pages",len(images),"different stills")
script.subset_fonts(fallback=True)
# A single glyph may cover both a common Chinese character and a CJK compatibility
# character. Use the exact input code point in ToUnicode for full-text search.
seen=set()
for p in script:
    for ref,_,_,_,tag,enc in p.get_fonts():
        if tag not in chars or ref in seen:continue
        seen.add(ref)
        assert enc=="Identity-H"
        key,val=script.xref_get_key(ref,"ToUnicode")
        assert key=="xref"
        stream=int(val.split()[0])
        cmap=script.xref_stream(stream).split(b'endcodespacerange')[0]+b'endcodespacerange\n'
        glyphs=sorted((faces[tag].has_glyph(ord(c)),c) for c in chars[tag])
        assert len(set(g for g,_ in glyphs))==len(glyphs)
        for i in range(0,len(glyphs),90):
            part=glyphs[i:i+90]
            cmap+=f'{len(part)} beginbfchar\n'.encode()
            for gid,c in part:
                cmap+=f'<{gid:04x}> <{c.encode("utf-16-be").hex()}>\n'.encode()
            cmap+=b'endbfchar\n'
        cmap+=b'endcmap\nCMapName currentdict /CMap defineresource pop\nend\nend\n'
        script.update_stream(stream,cmap)
book=fitz.open()
book.insert_pdf(origin)
book.insert_pdf(script)
def jump(pgno,rect,where,offset=0):
    book[pgno].insert_link({'kind':fitz.LINK_GOTO,'from':fitz.Rect(rect),'page':where,'to':fitz.Point(0,offset),'zoom':0})
for who,box,where,offset in links:jump(who,box,where,offset)
for j,a in enumerate(acts,1):
    ref=book[0].search_for(a['title'])
    assert ref,(j,a["title"])
    pos=ref[-1]
    jump(0,(L,pos.y0-4,R,pos.y1+4),j)
    pg=book[j]
    photos=sorted(pg.get_image_info(),key=lambda im:(round(im['bbox'][1]),im['bbox'][0]))
    for ix,img in zip([a['still']]+a['pair'],photos):
        jump(j,img['bbox'],page_num(ix)-1,top(ix)-6)
    jump(j,(L,17,L+142,47),0)
    if j==6:jump(j,(L,660,R,724),8)
jump(0,book[0].get_image_info()[0]['bbox'],9)
toc=[[1,'故事线　那只饺子，留给谁？',1]]
for j,a in enumerate(acts,1):toc.append([2,f'{j:02d}　{a["title"]}　｜　镜 {a["range"]}',j+1])
toc.append([1,'分镜特写　第一朵烟花',9])
toc.append([1,'逐镜分镜　01–63',10])
for a in acts:
    toc.append([2,f'{a["range"]}　{a["title"]}',page_num(a['a']),top(a['a'])-6])
    for i in range(a['a'],a['b']+1):
        s=shots[i-1]
        toc.append([3,f'{s["shot"]}　{s["name"]}　{tc(s["n"])}',page_num(i),top(i)-6])
book.set_toc(toc,collapse=2)
book.set_metadata({'title':'烟火闹 · Bustling Life | 故事线与分镜图册',
    'author':'烟火闹','subject':'钢琴独奏曲 MV 七段故事、第一朵烟花与 63 个镜头',
    'keywords':'烟火闹, 春节, 分镜, Bustling Life, 钢琴独奏, 120 fps',
    'creationDate':fitz.get_pdf_now()})
book.set_pagemode("UseOutlines")
book.set_pagelayout("OneColumn")
book.save(OUT/(BOOK+'.pdf'),garbage=4,deflate=True,deflate_fonts=True,use_objstms=1)
print(BOOK,len(book),"pages",len(toc),"bookmarks",sum(len(p.get_links()) for p in book),"links")
