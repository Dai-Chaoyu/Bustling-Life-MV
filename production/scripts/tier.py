"""Set High tier in this project's Main 10 L5.2 files without re-encoding."""
import hashlib
from pathlib import Path
import shutil
import struct
import subprocess as sp
import sys

base = Path(__file__).resolve().parent
cache = base.parent/"cache"/"encode"
sample = cache/"quality-trial-portrait.mov"
test = cache/"trial-hightier.mov"
master = base.parent.parent/"releases"/"bustling-life-4k120-master.mov"
proof = base.parent/"checks"/"bitrate-tier-check.txt"


def config(file):
    # hvc1 keeps its parameter sets in hvcC. Only read the movie box.
    with file.open("rb") as reader:
        while True:
            begin = reader.tell()
            length, typ = struct.unpack(">I4s",reader.read(8))
            if length == 1:
                length = int.from_bytes(reader.read(8),"big")
            assert length >= 8
            if typ == b"moov":
                start = reader.tell()
                data = reader.read(begin+length-start)
                break
            reader.seek(begin+length)
    assert data.count(b"hvcC") == 1
    pos = data.index(b"hvcC")+4
    size = int.from_bytes(data[pos-8:pos-4],"big")-8
    blob = data[pos:pos+size]
    assert size == len(blob) == 112 and blob[0]==1 and blob[12]==156
    assert blob[22]==3 and b"hvc1" in data[:pos]
    # Three instances of the general_tier_flag. The NAL header is two bytes.
    flags = [1]
    cursor = 23
    for nal in [32,33,34]:
        assert blob[cursor]==0x80|nal and blob[cursor+1:cursor+3]==b"\x00\x01"
        count = int.from_bytes(blob[cursor+3:cursor+5],"big")
        cursor += 5
        assert blob[cursor]>>1 == nal
        if nal in (32,33):
            flags.append(cursor + (6 if nal==32 else 3))
        cursor += count
    assert cursor == size and flags==[1,34,60]
    assert blob[1] in (2,34) and all(blob[i]==blob[1] for i in flags)
    return start+pos,blob,flags


def verify_header(file):
    cmd=["ffmpeg","-v","info","-hide_banner","-i",file,"-map","0:v:0","-frames:v","1","-bsf:v","trace_headers","-c","copy","-f","null","-"]
    trace=sp.run(cmd,capture_output=True,text=True,check=True).stderr
    for name,val in (("general_tier_flag",1),("general_profile_idc",2),("general_level_idc",156)):
        match=[s.rsplit(" ",1)[-1] for s in trace.splitlines() if name in s]
        assert match==[str(val)]*2,(name,match)


def qualify(file):
    pos,raw,flags=config(file)
    if raw[1]==34:
        verify_header(file)
        return
    # Preserve the unmodified decoder record and write just that record back.
    backup=cache/(file.stem+".hvcC")
    if backup.exists():
        assert backup.read_bytes()==raw
    else:
        backup.write_bytes(raw)
    buf=bytearray(raw)
    for i in flags:
        buf[i] |= 0x20
    with file.open("r+b") as fd:
        fd.seek(pos)
        assert fd.read(len(raw))==raw
        fd.seek(pos)
        try:
            assert fd.write(buf)==len(buf)
            fd.flush()
            assert config(file)[1]==buf
            verify_header(file)
        except BaseException:
            fd.seek(pos)
            fd.write(raw)
            raise


def decoded(file):
    return sp.check_output(["ffmpeg","-v","error","-xerror","-i",file,"-map","0:v","-map","0:a",
             "-pix_fmt","yuv420p10le","-c:a","pcm_f32le","-c:v","rawvideo","-f","streamhash","-hash","sha256","-"],text=True)


def normalized_hash(file,high):
    pos,head,flags=config(file)
    assert high == bool(head[1]&32)
    plain=bytearray(head)
    for i in flags:
        plain[i] &= 0xdf
    h=hashlib.sha256()
    with file.open("rb") as f:
        while f.tell()<pos:
            h.update(f.read(min(pos-f.tell(),4<<20)))
        assert f.read(len(head))==head
        h.update(plain)
        h.update(f.read())
    return h.hexdigest()


if __name__=="__main__":
    assert __debug__
    if sys.argv[1]=="trial":
        shutil.copyfile(sample,test)
        qualify(test)
        a=sample.read_bytes()
        b=test.read_bytes()
        diff=[i for i,(p,q) in enumerate(zip(a,b)) if p!=q]
        assert len(a)==len(b) and len(diff)==3 and all(a[i]^b[i]==32 for i in diff)
        before=decoded(sample)
        after=decoded(test)
        assert before==after and len(before.splitlines())==2
        result=("两秒试片共 240 帧，对照文件仅有三个码率档位位元不同。\n修正前后视频和音频解码值相同。\n"+before)
        proof.write_text(result,encoding="utf-8")
        print(result)
    elif sys.argv[1]=="encode":
        rendered=cache/"bustling-life-rendering.mov"
        assert config(rendered)[1]==config(sample)[1] and "240 帧" in proof.read_text(encoding="utf-8")
        qualify(rendered)
    elif sys.argv[1]=="master":
        assert config(master)[1]==config(sample)[1] and "240 帧" in proof.read_text(encoding="utf-8")
        before=normalized_hash(master,False)
        assert before in (base.parent/"checks"/"master-acceptance.txt").read_text(encoding="utf-8")
        qualify(master)
        assert normalized_hash(master,True)==before
        result=("母版 HEVC Main 10 Level 5.2 高码率档位复核通过。\n"
                "将三个档位位元还原后，全文件 SHA-256 与修正前完全一致，媒体数据保持原样。\n"
                "归一化 SHA-256    "+before+"\n")
        with proof.open("a",encoding="utf-8") as f:
            f.write(result)
        print(result)
    else:
        raise ValueError("trial or master")
