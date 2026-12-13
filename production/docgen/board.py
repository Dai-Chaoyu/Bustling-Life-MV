from model import *
import xlsxwriter
from functools import lru_cache
from xlsxwriter.image import Image

wb=xlsxwriter.Workbook(OUT/(BOARD+'.xlsx'),{'tmpdir':str(D/'preview'),'strings_to_urls':False})
wb.set_properties({'title':'烟火闹 · Bustling Life | 结构化分镜稿','subject':'成片 63 镜与 36 个音乐卡点','author':'烟火闹','keywords':'钢琴独奏曲, MV, 烟火闹'})
tabs=['故事索引','逐镜分镜','剪辑数据','音乐卡点']
worksheets=[wb.add_worksheet(t) for t in tabs]
white='FFFFFF'
cream="F9F6EF"
slate="F1F5F6"
base='PingFang SC'
latin='Arial'
timefmt='mm:ss.000'
fmtsec='0.000'
zfill='00'
warm="FCF0E7"
tints=["F9E2D7","F4E6D7","DCEBF1","CDE3EA","F8E5CB","FAD9D2","DDE8ED"]
@lru_cache(None)
def fmt(bg=white,fg=ink,size=11,bold=False,side='center',wrap=False,number='',line=True,face=base,indent=0,under=False):
    f=dict(font_name=face,font_size=size,bold=bold,font_color='#'+fg,align=side,valign='vcenter',
           bg_color='#'+bg,text_wrap=wrap,indent=indent,underline=1 if under else 0)
    if line:f.update(bottom=1,bottom_color="#DFE6E6")
    if number:f["num_format"]=number
    return wb.add_format(f)

def txt(bg,fg=ink,size=11,bold=False):
    return fmt(bg,fg,size,bold,'left',True,indent=1)
def num(bg,style='0',fg=ink,bold=False,size=10.5):
    return fmt(bg,fg,size,bold,number=style,face=latin)
def tim(bg,fg=ink,bold=False):
    return num(bg,timefmt,fg,bold,10.8)
def durval(f):
    return f/(FPS*86400)

def navigation(ws,c1,c2,target,style,name):
    if c2>c1:ws.merge_range(1,c1,1,c2,"",style)
    ws.write_url(1,c1,"internal:'"+target+"'!A1",style,name)
def layout(k,head,info,cols,widths,ends,frozen=2,numrows=63,sift=True,zoom=85):
    ws=worksheets[k]
    assert len(cols)==len(widths)==ends[-1]+1
    ws.set_zoom(zoom)
    ws.set_tab_color('#'+[sand,red,blue,'986641'][k])
    ws.hide_gridlines(2)
    ws.set_landscape()
    ws.set_paper(8)
    ws.center_horizontally()
    ws.set_margins(left=.27,right=.27,top=.34,bottom=.46)
    ws.fit_to_pages(1,1 if k==0 else 0)
    ws.repeat_rows(0,3)
    ws.freeze_panes(4,frozen)
    ws.set_footer('&L&8烟火闹    /    BUSTLING LIFE&C&8'+tabs[k]+'&R&8&P  /  &N',{'margin':.21})
    ws.print_area(0,0,3+numrows,len(cols)-1)
    for i,w in enumerate(widths):ws.set_column_pixels(i,i,w)
    for r,h in enumerate([54,34,38,39]):ws.set_row_pixels(r,h)
    ws.merge_range(0,0,0,ends[1],"烟火闹     /     "+tabs[k],fmt(ink,white,17,True,'left',line=False,indent=1))
    ws.merge_range(0,ends[1]+1,0,ends[3],head,fmt(ink,"F0D5AB",11.5,True,"right",line=False,indent=1))
    for j,end in enumerate(ends):
        begin=0 if j==0 else ends[j-1]+1
        style=fmt([sand,red,blue,'986641'][k] if j==k else "E7EEF0",white if j==k else blue,10.8,True,line=False)
        label=f'0{j+1}     {tabs[j]}'
        if j==k:
            ws.merge_range(1,begin,1,end,label,style)
        else:navigation(ws,begin,end,tabs[j],style,label)
    ws.merge_range(2,0,2,ends[-1],info,fmt(cream,muted,10.4,False,'left',line=False,indent=1))
    for i,key in enumerate(cols):
        ws.write(3,i,key,fmt("29495B" if i>=frozen else "19374B",white,10.5,True,line=False))
    if sift:ws.autofilter(3,0,3+numrows,len(cols)-1)
    return ws

def jpg(ws,r,c,i,wide,bg,dx=8,dy=8):
    im=Image(str(shotimage(i,True)))
    assert im.width==588 and im.height==252 and wide%7==0
    opts={'x_scale':wide/im.width*im.x_dpi/96,'y_scale':(wide*3/7)/im.height*im.y_dpi/96,
          'x_offset':dx,'y_offset':dy,'object_position':4,
          'description':f'成片第 {i:02d} 镜　{shots[i-1]["name"]}　{tc(shots[i-1]["rep"])}'}
    ws.write_blank(r,c,None,fmt(bg))
    ws.insert_image(r,c,im,opts)

def jump(ws,r,c,k,row,label,bg,color=blue):
    ws.write_url(r,c,f"internal:'{tabs[k]}'!A{row}",fmt(bg,color,11,True,under=True),label)

ws=layout(0,'BUSTLING LIFE     /     04:56.417      ·      7 段      ·      63 镜      ·      36 个卡点',
    '点按上方栏目切换工作表，点按下方镜号跳至段落首镜。时间按钢琴录音与成片标记。第 49 镜先看江面，03:35.083 才出现第一道上升的光。',
    ['段','段落','成片画面','镜号','入点','出点','故事动作','音乐与剪辑'],
    [62,165,219,94,118,118,354,334],[1,3,6,7],2,7,False,87)
for j,a in enumerate(acts):
    r=4+j
    bg=white if j%2==0 else slate
    ws.set_row_pixels(r,103)
    ws.write_number(r,0,a['i'],num(a['color'],'00',white,True,14))
    ws.write(r,1,a['title']+'\n'+a['part'],fmt(bg,a['color'],11.3,True,wrap=True))
    jpg(ws,r,2,a['still'],203,bg)
    jump(ws,r,3,1,a['a']+4,a['range'],bg,a['color'])
    ws.write_number(r,4,durval(a['lo']),tim(bg))
    ws.write_number(r,5,durval(a['hi']),tim(bg))
    ws.write(r,6,a['desc'],txt(bg,ink,11.6))
    ws.write(r,7,a['beat'],txt(bg,muted,11.2))
ws=layout(1,'BUSTLING LIFE     /     成片画面      ·      01 – 63',
    '点按镜号查看剪辑数据与取样帧。可按段落、景别等筛选。每格选用镜内一帧，出点为下一镜入点或全片结束位置。',
    ['镜号','镜头名','段落','成片画面','场景','入点','出点','秒数','景别与机位','运镜与焦点','画面与动作','剪辑与呼应','音乐落点','光色'],
    [74,126,127,247,108,113,113,77,122,149,261,232,213,134],[1,7,10,13],2,63,True,77)
for j,s in enumerate(shots):
    r=4+j
    bg=white if j%2==0 else slate
    col=s['act']['color']
    ws.set_row_pixels(r,115)
    jump(ws,r,0,2,r+1,s['shot'],tints[s['act']['i']-1],col)
    ws.write(r,1,s['name'],fmt(bg,col,11.7,True,wrap=True))
    ws.write(r,2,s['act']['title'],fmt(bg,muted,10.2,wrap=True))
    jpg(ws,r,3,s['i'],231,bg)
    ws.write(r,4,s['loc'].replace('／','\n'),fmt(bg,muted,10.7,wrap=True))
    ws.write_number(r,5,durval(s['n']),tim(bg,col,True))
    ws.write_number(r,6,durval(s['end']),tim(bg))
    ws.write_number(r,7,s['dur']/FPS,num(bg,fmtsec))
    ws.write(r,8,s['scale'],fmt(bg,blue,10.9,True,wrap=True))
    for c,key,fg in [(8,'move',ink),(9,'body',ink),(10,'edit',ink),(11,'rhythm',col),(12,'pal',muted)]:
        ws.write(r,c+1,s[key],txt(bg,fg,11.0))

ws=layout(2,'BUSTLING LIFE     /     4032 × 1728      ·      120 fps      ·      35,570 帧',
    '从第 0 帧起算，含入点、不含出点。首音指镜内第一组琴音，「延后帧」为首音帧减去入帧。小节范围按镜内音符起点统计。取样帧对应分镜图。',
    ['镜号','镜头名','入点','出点','入帧','出帧','帧数','秒数','小节范围','首音小节','首音拍位','首音帧','延后帧','转入方式','取样帧','底画文件'],
    [74,135,116,116,99,99,87,94,108,108,109,92,92,171,96,179],[1,7,12,15],2,63,True,83)
def calc(ws,r,c,x,sty,value):
    ws.write_formula(r,c,'='+x,sty,value)
for j,s in enumerate(shots):
    r=4+j
    m=r+1
    bg=white if j%2==0 else slate
    co=s['act']['color']
    ws.set_row_pixels(r,36)
    ws.write_number(r,0,s["i"],num(co,zfill,white,True,11.5))
    ws.write(r,1,s['name'],fmt(bg,co,11,True,wrap=True))
    calc(ws,r,2,f'E{m}/120/86400',tim(bg,co,True),durval(s['n']))
    calc(ws,r,3,f'F{m}/120/86400',tim(bg),durval(s['end']))
    ws.write_number(r,4,s["n"],num(bg))
    ws.write_number(r,5,s["end"],num(bg))
    calc(ws,r,6,f'F{m}-E{m}',num(bg,'0',blue,True),s["dur"])
    calc(ws,r,7,f'G{m}/120',num(bg,fmtsec),s["dur"]/FPS)
    ws.write_string(r,8,s["bar"],fmt(bg,muted,10.5))
    ws.write_number(r,9,s['firstbar'],num(bg))
    ws.write_number(r,10,float(s['beat'].split('/')[-1]),num(bg,'General'))
    ws.write_number(r,11,s['at'],num(bg))
    calc(ws,r,12,f'L{m}-E{m}',num(warm if s['lead'] else bg,'0',red if s['lead'] else muted,bool(s['lead'])),s['lead'])
    ws.write(r,13,s['cut'],fmt(bg,blue,10.5))
    ws.write_number(r,14,s['rep'],num(bg))
    ws.write_string(r,15,s['art'],fmt(bg,muted,10.3,face=latin))
ws=layout(3,'BUSTLING LIFE     /     钢琴录音     ×     MIDI      ·      36 个卡点',
    '点按镜号可回看分镜。按成片时间定位，时差为成片时间减 MIDI 时间。镜内帧从 0 开始。音高从低至高排列，中央 C 记作 C4，力度逐项对应。',
    ['镜号','动作','成片时间','MIDI 时间','时差 / 秒','成片帧','镜内帧','小节','拍位','音高','力度','画面落点','剪辑提示'],
    [74,140,125,128,105,93,95,78,78,192,185,279,332],[1,4,10,12],2,len(events),True,81)
for j,e in enumerate(events):
    r=4+j
    m=r+1
    ws.set_row_pixels(r,64)
    s=shots[e["shot"]-1]
    co=s['act']['color']
    strong=e['f'] in (12374,12801,16231,24001,25756,25810,25916,35080)
    bg=warm if strong else (white if j%2==0 else slate)
    jump(ws,r,0,1,e['shot']+4,s['shot'],tints[s['act']['i']-1],co)
    ws.write(r,1,e['name'],fmt(bg,co,11.3,True,wrap=True))
    calc(ws,r,2,f'F{m}/120/86400',tim(bg,red if e['f']==25810 else ink,True),durval(e['f']))
    ws.write_number(r,3,e['midi']/86400,tim(bg,muted))
    calc(ws,r,4,f'(C{m}-D{m})*86400',num(bg,'+0.000;-0.000;0.000',blue),e['seconds']-e['midi'])
    for c,key in [(5,'f'),(6,'inshot'),(7,'bar'),(8,'pos')]:
        ws.write_number(r,c,e[key],num(bg,'General' if c==8 else '0',ink,c==7))
    ws.write_string(r,9,e['notes'],fmt(bg,blue,10.3,True,wrap=True,face=latin))
    ws.write_string(r,10,e['velocity'],fmt(bg,muted,10.2,False,wrap=True,face=latin))
    ws.write(r,11,e['action'],txt(bg,ink,11.1))
    ws.write(r,12,e['comment'],txt(bg,ink,10.8))
worksheets[0].activate()
wb.close()
print(BOARD, [sum(1 for v in w.table.values() if v) for w in worksheets])
