"""Daha dogal siren, istasyon uyarisi ve ekipman giyme sesleri (numpy + scipy).
Calistir: python generate_audio_v2.py  -> wav dosyalari bu klasore yazilir."""
import wave
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve

SR = 48000
rng = np.random.default_rng(7)

def bp(x, lo, hi, order=2):
    return sosfilt(butter(order, [lo, hi], "bandpass", fs=SR, output="sos"), x)

def lp(x, f, order=2):
    return sosfilt(butter(order, f, "lowpass", fs=SR, output="sos"), x)

def save(name, x, rms=None, peak=0.7):
    x = np.asarray(x, float)
    x = x - x.mean()
    if rms:
        x = x * (rms / x.std())
    m = np.abs(x).max()
    if m > peak:
        x = x * (peak / m)
    with wave.open(name, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((x * 32767).astype("<i2").tobytes())
    print(name, "%.2f sn" % (len(x) / SR), "rms %.3f" % x.std())

def street(n, decay, wet):
    ir = rng.standard_normal(n) * np.exp(-np.arange(n) / (decay * SR))
    ir = lp(ir, 2200)
    ir[0] = 0
    return ir / np.sqrt((ir ** 2).sum()) * wet

def siren():
    # 8 saniyelik tek uluma: yavas yukselir, daha yavas iner. Dongu dikissizdir.
    n = 8 * SR
    t = np.arange(n) / SR
    up = 0.5 - 0.5 * np.cos(np.pi * np.clip(t / 3.0, 0, 1))
    down = 0.5 + 0.5 * np.cos(np.pi * np.clip((t - 3.0) / 5.0, 0, 1))
    c = np.where(t < 3.0, up, down)
    f = 480 + 560 * c
    cyc = f.sum() / SR
    f = f * (round(cyc) / cyc)
    ph = 2 * np.pi * np.cumsum(f) / SR
    s = np.sin(ph) + 0.28 * np.sin(2 * ph) + 0.12 * np.sin(3 * ph) + 0.05 * np.sin(4 * ph)
    s *= 0.75 + 0.25 * c
    s3 = np.tile(s, 3)
    s3 = lp(s3, 2600)
    wet = fftconvolve(s3, street(SR, 0.22, 0.45))[: len(s3)]
    return (s3 + wet)[n: 2 * n]

def alarm():
    # Istasyon uyarisi: iki yumusak gong + kisa cift ton
    n = int(3.6 * SR)
    t = np.arange(n) / SR
    o = np.zeros(n)
    for t0, f0, a in ((0.0, 660, 1.0), (0.55, 528, 1.0), (1.5, 660, 0.8), (2.05, 528, 0.8)):
        k = t >= t0
        d = t[k] - t0
        e = np.exp(-d / 0.55) * np.clip(d / 0.008, 0, 1)
        o[k] += a * e * (np.sin(2 * np.pi * f0 * d) + 0.35 * np.sin(2 * np.pi * 2 * f0 * d) * np.exp(-d / 0.2)
                         + 0.12 * np.sin(2 * np.pi * 3.01 * f0 * d) * np.exp(-d / 0.1))
    o = o + fftconvolve(o, street(SR // 2, 0.18, 0.3))[:n]
    return o * np.clip((3.6 - t) / 0.3, 0, 1)

def cloth(dur, hits):
    n = int(dur * SR)
    t = np.arange(n) / SR
    env = np.zeros(n)
    for t0, w, a in hits:
        env += a * np.exp(-((t - t0) / w) ** 2)
    g = np.interp(t, np.arange(0, dur + 0.02, 0.02), rng.uniform(0.35, 1.0, int(dur / 0.02) + 2)[: len(np.arange(0, dur + 0.02, 0.02))])
    x = bp(rng.standard_normal(n), 350, 4200) + 0.5 * bp(rng.standard_normal(n), 120, 420)
    return x * env * g

def zipper():
    n = int(0.75 * SR)
    t = np.arange(n) / SR
    f = 70 + 90 * np.clip(t / 0.6, 0, 1)
    ph = np.cumsum(f) / SR
    tick = np.exp(-(ph % 1.0) * 9)
    x = bp(rng.standard_normal(n), 1800, 6500) * tick
    return x * np.clip(t / 0.04, 0, 1) * np.clip((0.7 - t) / 0.06, 0, 1)

def buckle():
    n = int(0.45 * SR)
    t = np.arange(n) / SR
    o = np.zeros(n)
    for t0, a in ((0.03, 0.7), (0.16, 1.0)):
        k = t >= t0
        d = t[k] - t0
        for f0, q in ((1850, 0.018), (3120, 0.012), (4700, 0.007), (420, 0.03)):
            o[k] += a * np.sin(2 * np.pi * f0 * d) * np.exp(-d / q)
        o[k] += a * 0.8 * rng.standard_normal(k.sum()) * np.exp(-d / 0.004)
    return lp(o, 6000)

if __name__ == "__main__":
    save("Truck_Siren.wav", siren(), rms=0.20)
    save("Station_Alarm.wav", alarm(), peak=0.55)
    save("Gear_Cloth.wav", cloth(1.5, ((0.3, 0.16, 1.0), (0.75, 0.2, 0.8), (1.15, 0.13, 0.9))), rms=0.075, peak=0.5)
    save("Gear_Zip.wav", zipper(), rms=0.07, peak=0.45)
    save("Gear_Buckle.wav", buckle(), peak=0.4)
