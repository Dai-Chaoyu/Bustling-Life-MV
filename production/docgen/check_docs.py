from model import *
from zipfile import ZipFile
import fitz, openpyxl, docx
from hashlib import sha256
from datetime import time,timedelta
from math import isclose
from lxml.etree import fromstring
import re,sys
FOLDER=ROOT/"documents" if "--delivered" in sys.argv else OUT
word=FOLDER/(STORY+".docx")
xls=FOLDER/(BOARD+".xlsx")
pdf=FOLDER/(BOOK+".pdf")
def flat(s):
    return re.sub(r'[\s\u00a0\u3000]+','',s)
def millis(t):
    assert isinstance(t,(time,timedelta)),(t,type(t))
    value=(t.hour*3600+t.minute*60+t.second+t.microsecond/1e6) if isinstance(t,time) else t.total_seconds()
    return round(value*1000)
def verify_tc(t,frames):
    assert millis(t)==round(frames*1000/FPS),(t,millis(t),frames)
def match(t,substr,loc):
    assert flat(substr) in flat(t),(loc,substr)
def positive_frames():
    seq=[(s['n'],s['end']) for s in shots]
    assert seq[0][0]==0 and seq[-1][1]==35570
    assert all(e==n for (_,e),(n,_) in zip(seq,seq[1:]))
    assert sum(s['dur'] for s in shots)==35570
    assert len(set(s['rep'] for s in shots))==63
    byframe={e["f"]:e for e in events}
    for f,m,b,ix in [(12374,58,1,20),(12801,60,1,21),(16231,76,1,30),(24001,109,1,41),
                     (25756,116,4,49),(25810,117,1,49),(25916,117,3,49),(35080,159,1,63)]:
        e=byframe[f]
        assert (e['bar'],e['pos'],e['shot'])==(m,b,ix),e
    assert (byframe[25810]['midi'],byframe[25810]['tc'])==(214.34562,'03:35.083')
    assert "空碗" not in acts[2]['desc']
    assert "第 45 镜" in shots[25]['edit'] and "第 26 镜" in shots[44]['edit']
    print('✓ 连续 35570 帧，七段完整，63 个分镜、36 个卡点与成片剪辑、MIDI 对齐表一致')
def zipped(src):
    with ZipFile(src) as z:
        assert z.testzip() is None
        for name in z.namelist():
            if name.endswith('.xml') or name.endswith('.rels'):
                tree=fromstring(z.read(name))
                if name.endswith('.rels'):
                    assert all(elem.get("TargetMode")!="External" for elem in tree),(name,"外部引用")
def verify_story():
    zipped(word)
    doc=docx.Document(word)
    assert len(doc.inline_shapes)==22
    assert len(doc.tables)==8
    assert len(doc.tables[0].rows)==7
    for pidx,pic in zip([1]+[ix for a in acts for ix in (a['still'],*a['pair'])],doc.inline_shapes):
        assert abs(pic.width/pic.height-7/3)<.001
        rid=pic._inline.xpath('.//a:blip')[0].get('{http://schemas.openxmlformats.org/officeDocument/2006/relationships}embed')
        img=doc.part.related_parts[rid].blob
        assert img==shotimage(pidx).read_bytes()
    body='\n'.join(p.text for p in doc.paragraphs)
    assert "那只饺子，留给谁？" in body
    ref=fitz.open(D/'preview'/(STORY+'.pdf'))
    assert len(ref)==8
    for a,pg in zip(acts,list(ref)[1:]):
        for par in [a['title'],a['tag'],*a['paras'],a['beat']]:
            match(body,par,"Word")
            match(pg.get_text(),par,pg.number+1)
        for cap in a['capt']:match(pg.get_text(),cap,pg.number+1)
        assert len(pg.get_image_info())==3
    print('✓ Word 结构、七段正文、图注与 22 张内嵌图片均已校对，导出完整 8 页')
def verify_excel():
    zipped(xls)
    vals=openpyxl.load_workbook(xls,data_only=True)
    form=openpyxl.load_workbook(xls)
    assert vals.sheetnames==['故事索引','逐镜分镜','剪辑数据','音乐卡点']
    idx,boards,tech,cues=vals.worksheets
    hrefs=0
    for k,(ws,rows,filt) in enumerate(zip(vals.worksheets,[11,67,67,40],[None,'A4:N67','A4:P67','A4:M40'])):
        assert ws.freeze_panes=='C5' and ws.max_row==rows and ws.auto_filter.ref==filt
        for cell in ws._cells.values():
            assert cell.data_type!='e',(ws.title,cell.coordinate)
            link=cell.hyperlink
            if link:
                sheet,coord=link.location.split('!')
                target=vals[sheet.strip("'")][coord]
                assert target.value is not None
                if cell.row>4:
                    assert coord=='A'+str(int(cell.value.split('–')[0])+4)
                hrefs+=1
        for c in form.worksheets[k]._cells.values():
            if c.data_type=='f':assert ws[c.coordinate].value is not None
    assert hrefs==118,hrefs
    for ws,ids,expectedcol in [(idx,[a['still'] for a in acts],2),(boards,list(range(1,64)),3)]:
        assert len(ws._images)==len(ids)
        for j,(oo,ix) in enumerate(zip(ws._images,ids)):
            a=oo.anchor
            assert (a._from.col,a._from.row)==(expectedcol,4+j)
            assert (a.to.col,a.to.row)==(expectedcol,4+j)
            assert oo._data()==shotimage(ix,True).read_bytes()
    for j,a in enumerate(acts):
        v=[c.value for c in idx[5+j]]
        assert v[1]==a['title']+'\n'+a['part'] and v[3]==a['range'] and v[6]==a['desc'] and v[7]==a['beat']
        verify_tc(v[4],a['lo'])
        verify_tc(v[5],a['hi'])
    for j,s in enumerate(shots):
        v=[c.value for c in boards[5+j]]
        assert v[0:3]==[s['shot'],s['name'],s['act']['title']]
        assert v[4].replace('\n','／')==s['loc']
        verify_tc(v[5],s['n'])
        verify_tc(v[6],s['end'])
        assert isclose(v[7],s['dur']/120)
        assert v[8:]==[s[k] for k in ('scale','move','body','edit','rhythm','pal')]
        t=[c.value for c in tech[5+j]]
        assert t[:2]==[s['i'],s['name']]
        verify_tc(t[2],s['n'])
        verify_tc(t[3],s['end'])
        assert t[4:7]==[s['n'],s['end'],s['dur']]
        assert isclose(t[7],s['dur']/120)
        assert t[8:]==[s['bar'],s['firstbar'],float(s['beat'].split('/')[-1]),s['at'],s['lead'],s['cut'],s['rep'],s['art']]
    for j,e in enumerate(events):
        v=[c.value for c in cues[5+j]]
        assert v[:2]==[f'{e["shot"]:02d}',e['name']]
        verify_tc(v[2],e['f'])
        assert abs(millis(v[3])-e['midi']*1000)<=.501
        assert isclose(v[4],e['seconds']-e['midi'])
        assert v[5:]==[e[k] for k in ('f','inshot','bar','pos','notes','velocity','action','comment')]
    proof=fitz.open(D/"preview"/(BOARD+".pdf"))
    assert sum(len(p.get_image_info()) for p in proof)==70
    sheets=''.join(p.get_text() for p in proof)
    assert "###" not in sheets and '#VALUE!' not in sheets and '#REF!' not in sheets
    for s in shots:
        for key in ('ts','te','name','scale','move','body','edit','rhythm','pal','art'):
            match(sheets,s[key],("Excel 导出",s['i'],key))
    for e in events:
        for key in ('name','tc','comment','action'):
            match(sheets,e[key],('Excel 导出',e['f'],key))
    print('✓ Excel 4 张工作表、70 个图片锚点、118 条工作簿链接与所有时间、帧数、节拍、力度及导出版面均通过')

def verify_pdf():
    d=fitz.open(pdf)
    assert len(d)==30 and not d.is_repaired
    toc=d.get_toc(simple=False)
    marks=[mark for mark in toc if mark[0]==3]
    assert len(marks)==63 and len(toc)==80
    assert [len(p.get_image_info()) for p in d]==[1]+[3]*7+[6]+[3]*21
    for page in d:
        txt=page.get_text()
        assert '�' not in txt and '\u0000' not in txt and '□' not in txt
        for bl in page.get_text("blocks"):
            assert 44<=bl[0] and bl[2]<W+1-44 and 9<bl[1]<=bl[3]<832,(page.number,bl[:4],bl[4][:30])
        for im in page.get_image_info():
            x,y,x1,y1=im['bbox']
            assert x>=49 and x1<=W-49 and y>=60 and y1<=790
            assert abs((x1-x)/(y1-y)-7/3)<.002
        for l in page.get_links():
            assert l['kind']==fitz.LINK_GOTO and 0<=l['page']<len(d)
    for j,a in enumerate(acts,1):
        for key in ['title','tag','beat']:
            match(d[j].get_text(),a[key],j)
        for par in a['paras']+a['capt']:match(d[j].get_text(),par,j)
        assert all(any(l['page']==9+(ix-1)//3 and abs(l['to'].y-(91+229*((ix-1)%3)))<1 for l in d[j].get_links()) for ix in [a['still'],*a['pair']])
    for f,img in zip([25809,25810,25856,25916,25954,25976],d[8].get_image_info(xrefs=True)):
        match(d[8].get_text(),tc(f),9)
        assert d.extract_image(img['xref'])['image']==still(f).read_bytes()
    assert sum(l['page']==25 for l in d[8].get_links())==6
    for j,s in enumerate(shots):
        page=d[9+j//3]
        assert marks[j][2]==page.number+1 and marks[j][1].endswith(s['ts'])
        assert abs(marks[j][3]['to'].y-(91+229*(j%3)))<.5
        y=97+229*(j%3)
        sub=page.get_text(clip=fitz.Rect(30,y-5,W-30,y+215))
        for key in ['shot','name','ts','te','sec','cut','loc','body','edit','rhythm','scale','pal','move','bar']:
            match(sub,s[key],('PDF',s['i'],key))
        match(sub,s['ts']+'–'+s['te'],('PDF',s['i'],'入出点'))
        match(sub,'F'+str(s['rep']),s['i'])
        im=page.get_image_info(xrefs=True)[j%3]
        assert d.extract_image(im['xref'])['image']==shotimage(s['i']).read_bytes()
    print(f'✓ PDF {len(d)} 页、{len(toc)} 个书签、{sum(len(p.get_links()) for p in d)} 处跳转、63 个镜头和特写六帧逐项核对')
W=595.304
if __name__=='__main__':
    import traceback
    fails=0
    for case in [positive_frames,verify_story,verify_excel,verify_pdf]:
        try:case()
        except Exception:
            fails+=1
            traceback.print_exc()
    assert fails==0,fails
    if FOLDER==ROOT/"documents":
        for item in [word,xls,pdf]:
            assert sha256(item.read_bytes()).digest()==sha256((OUT/item.name).read_bytes()).digest()
            print(item.name,item.stat().st_size,'B',sha256(item.read_bytes()).hexdigest()[:16])
