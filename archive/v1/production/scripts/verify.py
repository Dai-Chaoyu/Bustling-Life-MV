"""Check the two delivered films. Run from the project root in the Fridish environment."""
from pathlib import Path
import hashlib
import json
import subprocess as sp
import sys
import numpy as np

root = Path(__file__).resolve().parent.parent.parent
audit = root/"production"/"checks"
master = root/"releases"/"bustling-life-4k120-master.mov"
portable = root/"releases"/"bustling-life-widescreen-60fps.mp4"
wav = root/"music"/"bustling-life-piano-v3.2.0.wav"
ff = ["ffmpeg", "-nostdin", "-v", "error", "-xerror"]
lines = []


def report(s):
    lines.append(s)
    print(s, flush=True)


def digest(source):
    h = hashlib.sha256()
    with source.open("rb") as f:
        for chunk in iter(lambda: f.read(4 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def inputs():
    for source, expected in (
        (wav, "f063c825379f2cefbe67b8787d4fe7a9561d209183aa31e3ceb26cce3ba9a530"),
        (root/"music"/"bustling-life-piano.mid", "c447137a6c8b1ff21feab1447f35d752b6b44b6b524eedd660d95b942457a7f8"),
        (root/"music"/"track-notes.txt", "b2e79d3538372ec367d12682e6ca52d28eb949308c8a6a7a0608fcc5984b6c02"),
    ):
        assert digest(source) == expected, source
        report(f"源文件保持原样    {source.name}    {expected}")


def check_streams(file, high):
    movie = json.loads(sp.check_output(["ffprobe", "-v", "error", "-show_streams", "-show_format", "-of", "json", file]))
    v, a = movie["streams"]
    count, fps, hz = (35570, 120, 96000) if high else (17785, 60, 48000)
    spec = dict(width=4032 if high else 2520, height=1728 if high else 1080,
                profile="Main 10" if high else "High", codec_name="hevc" if high else "h264",
                codec_tag_string="hvc1" if high else "avc1", pix_fmt="yuv420p10le" if high else "yuv420p",
                level=156 if high else 51, sample_aspect_ratio="1:1", display_aspect_ratio="7:3",
                color_space="bt709", color_transfer="bt709", color_range="tv", color_primaries="bt709",
                start_pts=0, time_base=f"1/{hz}", r_frame_rate=f"{fps}/1", avg_frame_rate=f"{fps}/1",
                nb_frames=str(count), duration_ts=800*count, field_order="progressive")
    for name, target in spec.items():
        assert v.get(name) == target, (name, target, v.get(name))
    assert a["codec_name"] == ("pcm_f32le" if high else "aac")
    assert a["sample_rate"] == str(hz) and a["channels"] == 2 and a["start_pts"] == 0
    assert a["time_base"] == f"1/{hz}"
    if high:
        assert a["duration_ts"] == 28456057
    else:
        assert abs(a["duration_ts"] - 28456057/2) <= 1024
    report(f"{file.name}  {file.stat().st_size:,} 字节  {movie['format']['duration']} 秒")
    report(f"{v['width']} × {v['height']}    每秒 {fps} 帧    21∶9    逐行    BT.709    {v['codec_name']} {v['profile']}    {v['pix_fmt']}")
    report(f"立体声    {a['codec_name']}    {hz} Hz    音频 {a['duration_ts']/hz:.9f} 秒    视频 {v['duration_ts']/hz:.9f} 秒")
    packets = sp.check_output(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "packet=pts,duration",
                               "-of", "csv=p=0", file], text=True)
    pts = sorted(tuple(map(int, p.split(",")[:2])) for p in packets.splitlines() if p.strip())
    assert len(pts) == count
    for i, pair in enumerate(pts):
        assert pair == (i*800, 800), (i, pair)
    report(f"检查 {count:,} 个视频显示时间戳，起点为零，间隔均为 {800}/{hz} 秒，没有漏帧或重叠。")
    return count, fps


def pcm_sha(file):
    return sp.check_output(ff+["-i", file, "-map", "0:a:0", "-c:a", "pcm_f32le", "-f", "hash", "-hash", "sha256", "-"],
                           text=True).strip().split("=")[1]


def check_audio(file, high):
    if high:
        expected = pcm_sha(wav)
        assert expected == pcm_sha(file) == "b17da626e91a854da8f1174ded8f3f4d82bc908c75087436dd6bd41923ff71e4"
        report(f"母版左右声道与原曲的 28,456,057 对浮点采样完全一致。\n解码 PCM 的 SHA-256    {expected}")
    else:
        def mono(p):
            raw = sp.check_output(ff+["-i", p, "-map", "0:a:0", "-ar", "24000", "-ac", "1", "-f", "f32le", "-"])
            return np.frombuffer(raw, dtype="<f4")
        x, y = mono(wav), mono(file)
        assert abs(len(x)-len(y)) < 1024, (len(x), len(y))
        values = []
        for second in [1, 36, 73, 104, 134, 181, 200, 214, 266, 291]:
            q = slice(second*24000,(second+4)*24000)
            values.append(np.corrcoef(x[q],y[q])[0,1])
        assert min(values) > .98, values
        report(f"AAC 全曲解码成功。在十处各取四秒，与原曲等时比较，最低波形相关系数为 {min(values):.6f}。")


def check_frames(file, count, fps, hardware):
    # Inspect the entire decoded luma sequence. No uncompressed images are cached.
    opt = ["-hwaccel", "videotoolbox"] if hardware else []
    cmd = ff+opt+["-i", file, "-map", "0:v:0", "-vf", "scale=224:96:flags=area:in_range=tv:out_range=pc,format=gray",
                  "-fps_mode", "passthrough", "-c:v", "rawvideo", "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    i, repeated, longest = 0, 0, 0
    mean, fire, glow = [], {}, {}
    previous = None
    with sp.Popen(cmd, stdout=sp.PIPE, bufsize=224*96*8) as decoder:
        while data := decoder.stdout.read(224*96):
            a = np.frombuffer(data,dtype=np.uint8).reshape(96,224)
            mean.append(a.mean())
            repeated = repeated+1 if data == previous else 0
            if 2*fps < i < 292*fps:
                longest = max(longest, repeated)
            previous = data
            frame = i*(120//fps)
            if 25756 <= frame <= 25812:
                fire[frame] = int(a[62:76,115:134].max())
            if 25900 <= frame <= 25922:
                glow[frame] = float(a[26:44,115:134].mean())
            i += 1
            if i % (fps*30)==0:
                print(f"已解码 {i} / {count} 帧", flush=True)
        assert decoder.wait() == 0
    assert count == i
    middle = mean[2*fps:292*fps]
    report(f"全片成功解码 {i:,} 帧。去掉首尾淡入淡出后，逐帧缩小取样的平均亮度范围为 {min(middle):.2f} 至 {max(middle):.2f}（满值 255），最长完全相同画面为 {longest+1} 帧。")
    assert min(middle)>4 and max(middle)<248 and longest<fps*.5
    assert mean[0]<2 and mean[-1]<2
    step = 120//fps
    before = max(v for k,v in fire.items() if k<25810)
    launch = fire[25810]
    gain = glow[25916]-glow[25916-step]
    report(f"江面起升位置此前的最高亮度为 {before}，03:35.083 升至 {launch}。03:35.967 绽放时，空中区域的平均亮度增加了 {gain:.1f}。")
    assert launch>200 and launch-before>65 and gain>28, (fire,glow)


def run():
    high = sys.argv[1] == "master"
    assert sys.argv[1] in ("master","portable") and __debug__
    file = master if high else portable
    report("《烟火闹》原声母版验收" if high else "《烟火闹》宽屏播放版验收")
    if high:
        from tier import verify_header
        verify_header(file)
        report("HEVC Main 10，Level 5.2，High tier。视频参数集与序列参数集一致。")
        inputs()
    count,fps = check_streams(file,high)
    check_audio(file,high)
    check_frames(file,count,fps,"metal" in sys.argv)
    report("成片 SHA-256    "+digest(file))
    report("各项检查通过。")
    path = audit/("master-acceptance.txt" if high else "playback-acceptance.txt")
    path.write_text("\n".join(lines)+"\n",encoding="utf-8")
    if (audit/"master-acceptance.txt").exists() and (audit/"playback-acceptance.txt").exists():
        (audit/"release-acceptance.txt").write_text("\n".join((audit/name).read_text(encoding="utf-8") for name in
                              ["master-acceptance.txt","playback-acceptance.txt","bitrate-tier-check.txt","motion-check.txt"]),encoding="utf-8")


if __name__ == "__main__":
    run()
