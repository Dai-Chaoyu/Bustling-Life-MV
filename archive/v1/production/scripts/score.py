"""Derive 120 Hz lighting cues from the unaltered piano performance."""
from pathlib import Path
import csv
import hashlib
import numpy as np
import soundfile as sf
from scipy import signal
from scipy.ndimage import gaussian_filter1d, maximum_filter1d

folder = Path(__file__).resolve().parent
source = folder.parent.parent / "music" / "bustling-life-piano-v3.2.0.wav"
with source.open("rb") as wave:
    digest = hashlib.sha256()
    for chunk in iter(lambda: wave.read(1024*1024), b""):
        digest.update(chunk)
assert digest.hexdigest() == "f063c825379f2cefbe67b8787d4fe7a9561d209183aa31e3ceb26cce3ba9a530"
pcm, sr = sf.read(source, dtype="float32")
assert pcm.shape == (28456057, 2) and sr == 96000
assert np.isfinite(pcm).all() and np.abs(pcm).max() < 1
frames = round(len(pcm)*120/sr)
mono = signal.resample_poly(pcm.mean(axis=1), 1, 8)
del pcm
# One analysis hop is exactly one video frame. The spectral flux peaks
# slightly ahead of a hammer strike because the analysis window is centred.
samples = mono[:100*frames].reshape(frames, 100)
rms = np.sqrt(gaussian_filter1d((samples**2).mean(axis=1), 5))
freq, _, spectrum = signal.stft(mono, 12000, nperseg=1536, noverlap=1436)
m = np.abs(spectrum[:, :frames])
del spectrum
flux = np.maximum(0, np.diff(np.log1p(3000*m[:500]), axis=1, prepend=0)).mean(axis=0)
peaks = signal.find_peaks(flux, prominence=.015, distance=9)[0]
strike = np.minimum(peaks+3, frames-1)

def norm(x, lo=3, hi=99):
    low, high = np.percentile(x, [lo, hi])
    return np.clip((x-low)/(high-low), 0, 1)

beats = np.zeros(frames, np.float32)
beats[strike] = np.clip((flux[peaks]-.018)/.125, 0, 1)
def release(x, tau):
    return np.minimum(1, signal.lfilter([1], [1, -np.exp(-1/(120*tau))], x))
accent = gaussian_filter1d(release(beats, .093), 1.85)
energy = norm(gaussian_filter1d(20*np.log10(rms+1e-7), 19), 4, 98)
glint = norm(gaussian_filter1d(np.sqrt(np.sum(m[200:]**2, axis=0)), 7))
bass = norm(gaussian_filter1d(np.sum(m[4:28], axis=0), 11))
cue = np.column_stack([energy, accent, glint, bass]).astype("<f4")
assert frames == 35570 and cue.shape == (frames, 4)
assert np.isfinite(cue).all() and 0 <= cue.min() and cue.max() <= 1.00001
assert all(min(abs(strike/120-s)) < .07 for s in [1.14, 13.89, 77.34, 140.80, 200., 213.06, 268.63, 292.33])
cue.tofile(folder.parent/"cache"/"piano.bin")
with (folder.parent/"checks"/"attacks.csv").open("w", encoding="utf-8-sig", newline="") as out:
    rows = csv.writer(out)
    rows.writerow(["时间（秒）", "帧序号（从零开始）", "起音强度", "低频", "高频"])
    for i in strike:
        rows.writerow([f"{i/120:.4f}", i, f"{beats[i]:.3f}", f"{bass[i]:.3f}", f"{glint[i]:.3f}"])
print("frames",frames, "strikes",len(strike),"start/end",strike[[0,-1]]/120)
for a,b in [(0,13.89),(13.89,77.34),(77.34,140.8),(140.8,200),(200,213.06),(213.06,268.63),(268.63,296.417)]:
    print(a, b, "mean energy, accent, high, bass", cue[round(a*120):round(b*120)].mean(axis=0))
