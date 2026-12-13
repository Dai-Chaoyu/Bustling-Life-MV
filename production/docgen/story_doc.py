from model import *
from docx import Document
from docx.shared import Pt, Mm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH as Align, WD_TAB_ALIGNMENT, WD_LINE_SPACING
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

doc=Document()
sec=doc.sections[0]
sec.page_width=Mm(210)
sec.page_height=Mm(297)
sec.left_margin=sec.right_margin=Mm(17.8)
sec.top_margin=Mm(19.0)
sec.bottom_margin=Mm(16.8)
sec.header_distance=Mm(9.8)
sec.footer_distance=Mm(8.9)
W=(sec.page_width-sec.left_margin-sec.right_margin)/12700
SER="Noto Serif SC"
SANS="PingFang SC"
def tag(k,**props):
    e=OxmlElement("w:"+k)
    for a,val in props.items():e.set(qn("w:"+a),str(val))
    return e
def styl(r,size,color,bold=False,east=SANS,latin="Arial"):
    r.font.name=latin
    r.font.size=Pt(size)
    r.font.color.rgb=RGBColor.from_string(color)
    r.bold=bold
    rf=r._element.get_or_add_rPr().rFonts
    rf.set(qn('w:eastAsia'),east)
    return r
def run(p,txt,size=11,color=ink,strong=False,east=SANS,latin="Arial"):
    return styl(p.add_run(txt),size,color,strong,east,latin)
def fmt(p,line=15,pre=0,post=0,align=Align.LEFT):
    p.alignment=align
    fmt=p.paragraph_format
    fmt.space_before=Pt(pre)
    fmt.space_after=Pt(post)
    fmt.line_spacing=Pt(line)
    fmt.widow_control=False
    fmt.keep_with_next=False
    pr=p._p.get_or_add_pPr()
    pr.append(tag("snapToGrid",val=0))
    return p
def para(line=15,pre=0,post=0,align=Align.LEFT):
    return fmt(doc.add_paragraph(),line,pre,post,align)
def rule(p,where="bottom",color="B7C3C9",width=5,space=5):
    b=tag("pBdr")
    b.append(tag(where,val="single",color=color,sz=width,space=space))
    p._p.get_or_add_pPr().append(b)
def righttab(p,x=W-2):
    p.paragraph_format.tab_stops.add_tab_stop(Pt(x),WD_TAB_ALIGNMENT.RIGHT)
def heading(p,txt,sz):
    p._p.get_or_add_pPr().append(tag("outlineLvl",val=0))
    run(p,txt,sz,ink,True,SER,"Crimson")
    return p
def table(n,ww):
    t=doc.add_table(rows=n,cols=len(ww))
    t.alignment=WD_TABLE_ALIGNMENT.CENTER
    t.autofit=False
    props=t._tbl.tblPr
    margins=tag("tblCellMar")
    for p in ("left","right","top","bottom"):margins.append(tag(p,w=0,type="dxa"))
    props.append(margins)
    for c,w in enumerate(ww):t.columns[c].width=Pt(w)
    for row in t.rows:
        row._tr.get_or_add_trPr().append(tag("cantSplit"))
        for col,cell in enumerate(row.cells):
            cell.width=Pt(ww[col])
            cell.vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER
    return t
def pict(p,ix,w,caption=None):
    pic=p.add_run().add_picture(str(shotimage(ix)),width=Pt(w))
    for edge in ("distL","distR","distT","distB"):pic._inline.set(edge,"0")
    pic._inline.docPr.set("descr",caption or f'镜头 {ix:02d}　{shots[ix-1]["name"]}')
    p.paragraph_format.line_spacing=1
    p.paragraph_format.keep_with_next=True
def field(p):
    fld=tag('fldSimple',instr='PAGE')
    p._p.append(fld)
    rr=run(p,"1",9,ink,True,latin='Georgia')
    fld.append(rr._r)

normal=doc.styles['Normal']
normal.font.name="Arial"
normal.font.size=Pt(10)
normal.element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"),SANS)
normal.paragraph_format.space_after=Pt(0)
normal.paragraph_format.line_spacing=1
normal.paragraph_format.widow_control=False
sec.header.paragraphs[0].style=sec.footer.paragraphs[0].style=normal
p=fmt(sec.header.paragraphs[0],12)
righttab(p)
run(p,"烟火闹",9,ink,True,SER);run(p,"    /    BUSTLING LIFE",8,sand,True,latin="Georgia")
run(p,"\t钢琴独奏曲   ·   故事线",8.5,muted)
rule(p,color="D0C7B7",width=5,space=4)
p=fmt(sec.footer.paragraphs[0],13)
righttab(p)
rule(p,where="top",color="D0C7B7",space=4)
run(p,"P I A N O    /    V 3 . 2 . 0",7.5,muted,True)
run(p,"\t故事线     /     ",8.3,muted);field(p)

# The opening image is the actual title card.
p=para(16,6,5);righttab(p)
run(p,"故事线",10,red,True);run(p,"     /     STORY",8.3,sand,True)
run(p,"\t04:56.417     ·     21∶9     ·     63 镜",9,muted)
pict(para(post=14),1,W-.8)
p=heading(para(35,0,5),"那只饺子，留给谁？",23)
run(para(20.5,1,6),"除夕夜，女孩提着鱼灯回家。爷爷奶奶和妈妈都已入座，她却把一只饺子放进空椅前的碗里。沿着这副多摆的碗筷，故事走出一户人家，走向许多没能回家的人。",12.1,ink,False,SER)
run(para(20.5,0,13),"烟花还没升起，花市的栗子已经炒热，灶上的饺子已经出锅。有人坐下来吃饭，有人放下筷子赶去值夜。这一晚的人间烟火，从第一声琴响就开始了。",12.1,ink,False,SER)
p=para(18,1,5);righttab(p)
run(p,"七段故事",10.3,red,True)
run(p,"\t镜号与时间按最终成片排列",8.3,muted)
rule(p,color="B7C5C9",width=5,space=3)
t=table(7,[27,121,105,148,W-401])
for j,a in enumerate(acts):
    row=t.rows[j]
    data=[(str(j+1).zfill(2),10,a["color"],True), (a['title'],10.5,ink,True),
          ("镜 "+a["range"],9.4,muted,False),(a["part"],9.4,ink,False),(tc(a["lo"]),9.4,muted,False)]
    for k,(txt,sz,c,bold) in enumerate(data):
        p=fmt(row.cells[k].paragraphs[0],16.5,6,6.5,Align.RIGHT if k==4 else Align.LEFT)
        run(p,txt,sz,c,bold,SANS,"Georgia" if k==0 else "Arial")
        edges=tag("tcBorders");edges.append(tag("bottom",sz="4",val="single",color="E2E7E7"))
        row.cells[k]._tc.get_or_add_tcPr().append(edges)
p=para(16,16,0)
run(p,"叙事线索     ",9.3,red,True)
run(p,"一盏鱼灯连起父女，一只碗引出守夜人，近窗和远山的灯火遥相呼应。",9.5,muted)
p=para(15,6,0)
run(p,"声音与文字     ",9.3,red,True)
run(p,"全程为原版钢琴独奏。画面仅在片头出现「烟火闹」与「Bustling Life」。",9.5,muted)
for a in acts:
    p=para(17,2,2)
    p.paragraph_format.page_break_before=True
    righttab(p)
    run(p,f'{a["i"]:02d}     /     {a["part"]}',10,a['color'],True)
    run(p,"\t"+a['time'],9.2,muted)
    p=heading(para(36,0,5),a["title"],24)
    righttab(p)
    run(p,"\t镜 "+a["range"],10,muted)
    pict(para(post=0),a["still"],W-.8)
    p=para(13.5,3,9);righttab(p)
    run(p,a["loc"],8.8,muted)
    run(p,f'\t镜 {a["still"]:02d}    /    {shots[a["still"]-1]["name"]}',8.5,a['color'],True)
    run(para(25,5,7),a["tag"],14.6,a['color'],True,SER)
    for i,par in enumerate(a["paras"]):
        run(para(20.5,0,6 if i<2 else 13),par,12.1,ink,False,SER)
    w=(W-10)/2
    t=table(1,[w,10,w])
    for j,ix in enumerate(a["pair"]):
        cell=t.cell(0,2*j)
        p=fmt(cell.paragraphs[0])
        pict(p,ix,w-.5)
        p=fmt(cell.add_paragraph(),13.8,4,0)
        run(p,f'{ix:02d}   ',8.6,a['color'],True)
        run(p,a["capt"][j],9.1,muted)
    p=para(16,16,0)
    rule(p,where="top",color="D1DBDE",space=4)
    run(p,"乐句     ",9,a["color"],True)
    run(p,a["beat"],9.7,muted)

doc.core_properties.title="烟火闹 · Bustling Life | 故事线"
doc.core_properties.subject="钢琴独奏曲 MV 七段故事与成片画面"
doc.core_properties.author="烟火闹"
doc.core_properties.keywords="烟火闹, Bustling Life, 春节, 故事线"
doc.core_properties.comments=""
doc.save(OUT/(STORY+".docx"))
print(STORY,len(doc.inline_shapes),"stills",W)
