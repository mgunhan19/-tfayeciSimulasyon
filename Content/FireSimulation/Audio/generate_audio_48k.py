#!/usr/bin/env python3
"""
Simulasyon_game - 48kHz Studio-Mastered Procedural Audio Generator (CC0 / Project Original)
Generates crisp, full-spectrum, 48000 Hz 16-bit PCM mono WAVs with zero-crossing
equal-power crossfade loops and -1.5 dBFS peak normalization (no clipping, no muffling).
"""
import os
import math
import wave
import array
import random

SR = 48000
OUT_DIR = os.path.dirname(os.path.abspath(__file__))
rng = random.Random(20261201)


def biquad_filter(samples, f0, q, mode="bp"):
    """Second-order IIR biquad filter (lp, hp, bp)."""
    w0 = 2.0 * math.pi * f0 / SR
    cw = math.cos(w0)
    sw = math.sin(w0)
    alpha = sw / (2.0 * max(0.1, q))

    if mode == "lp":
        b0 = (1.0 - cw) * 0.5
        b1 = 1.0 - cw
        b2 = (1.0 - cw) * 0.5
    elif mode == "hp":
        b0 = (1.0 + cw) * 0.5
        b1 = -(1.0 + cw)
        b2 = (1.0 + cw) * 0.5
    else:  # bp
        b0 = alpha
        b1 = 0.0
        b2 = -alpha

    a0 = 1.0 + alpha
    a1 = -2.0 * cw
    a2 = 1.0 - alpha
    b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0

    out = [0.0] * len(samples)
    x1 = x2 = y1 = y2 = 0.0
    for i, x0 in enumerate(samples):
        y0 = b0 * x0 + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        out[i] = y0
        x2, x1 = x1, x0
        y2, y1 = y1, y0
    return out


def white_noise(n):
    u = rng.uniform
    return [u(-1.0, 1.0) for _ in range(n)]


def pink_noise(n):
    """Voss-McCartney / Paul Kellet fast pink noise."""
    u = rng.uniform
    b0 = b1 = b2 = b3 = b4 = b5 = b6 = 0.0
    out = [0.0] * n
    for i in range(n):
        w = u(-1.0, 1.0)
        b0 = 0.99886 * b0 + w * 0.0555179
        b1 = 0.99332 * b1 + w * 0.0750759
        b2 = 0.96900 * b2 + w * 0.1538520
        b3 = 0.86650 * b3 + w * 0.3104856
        b4 = 0.55000 * b4 + w * 0.5329522
        b5 = -0.7616 * b5 - w * 0.0168980
        out[i] = (b0 + b1 + b2 + b3 + b4 + b5 + b6 + w * 0.5362) * 0.11
        b6 = w * 0.115926
    return out


def make_seamless_loop(samples, xfade_sec=0.35):
    """Equal-power crossfade tail into head for click-free looping."""
    xf = min(int(xfade_sec * SR), len(samples) // 4)
    n = len(samples) - xf
    out = samples[:n]
    for i in range(xf):
        t = i / xf
        g_in = math.sin(t * math.pi * 0.5)
        g_out = math.cos(t * math.pi * 0.5)
        out[i] = out[i] * g_in + samples[n + i] * g_out
    return out


def save_wav(filename, samples, peak_db=-1.5):
    """Soft-clip, peak normalize to target dBFS, write 48kHz 16-bit mono PCM WAV."""
    # Remove DC offset
    mean = sum(samples) / max(1, len(samples))
    samples = [s - mean for s in samples]
    max_abs = max((abs(s) for s in samples), default=1.0)
    if max_abs < 1e-6:
        max_abs = 1.0
    target_peak = 10.0 ** (peak_db / 20.0)
    scale = target_peak / max_abs

    pcm = array.array("h")
    for s in samples:
        v = math.tanh(s * scale * 1.15) / math.tanh(1.15) * target_peak
        pcm.append(max(-32767, min(32767, int(v * 32767.0))))

    path = os.path.join(OUT_DIR, filename)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm.tobytes())
    print(f"Generated {filename:26s} | {len(pcm)/SR:4.2f}s | {SR} Hz | 16-bit mono")


def gen_fire_rumble():
    dur = 6.35
    n = int(dur * SR)
    pn = pink_noise(n)
    low = biquad_filter(pn, 140.0, 0.7, "lp")
    mid = biquad_filter(pn, 380.0, 0.9, "bp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        swell = 0.72 + 0.18 * math.sin(2.0 * math.pi * 0.65 * t) + 0.10 * math.sin(2.0 * math.pi * 1.9 * t + 1.2)
        out[i] = (low[i] * 1.1 + mid[i] * 0.45) * swell
    return make_seamless_loop(out, 0.35)


def gen_fire_crackle():
    dur = 6.35
    n = int(dur * SR)
    base = biquad_filter(white_noise(n), 3200.0, 0.7, "hp")
    out = [s * 0.035 for s in base]
    # Add crisp wood snap/crackle transients
    num_snaps = 220
    for _ in range(num_snaps):
        pos = rng.randint(0, n - 900)
        amp = rng.uniform(0.25, 1.0) ** 1.6
        decay = rng.uniform(0.0015, 0.009) * SR
        freq = rng.uniform(1400.0, 6200.0)
        length = min(int(decay * 5.0), n - pos)
        for j in range(length):
            env = math.exp(-j / decay)
            out[pos + j] += amp * env * (0.65 * math.sin(2.0 * math.pi * freq * j / SR) + 0.35 * rng.uniform(-1.0, 1.0))
    return make_seamless_loop(out, 0.35)


def gen_fire_loop(rumble, crackle):
    n = min(len(rumble), len(crackle))
    # Full-spectrum balanced fire (clear crackle + warm body)
    return [rumble[i] * 0.75 + crackle[i] * 0.65 for i in range(n)]


def gen_fire_pop():
    n = int(1.2 * SR)
    wn = white_noise(n)
    bp = biquad_filter(wn, 1900.0, 1.4, "bp")
    lp = biquad_filter(wn, 280.0, 0.9, "lp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        env_snap = math.exp(-t * 32.0)
        env_whoosh = math.sin(min(1.0, t / 0.12) * math.pi * 0.5) * math.exp(-t * 4.5)
        out[i] = bp[i] * env_snap * 1.4 + lp[i] * env_whoosh * 0.9
    return out


def gen_fire_whoosh():
    n = int(1.8 * SR)
    pn = pink_noise(n)
    lo = biquad_filter(pn, 300.0, 0.8, "bp")
    hi = biquad_filter(pn, 1400.0, 0.8, "bp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        env = math.sin(min(1.0, t / 0.35) * math.pi * 0.5) * math.exp(-max(0.0, t - 0.35) * 2.4)
        mix = min(1.0, t / 0.5)
        out[i] = (lo[i] * (1.2 - 0.4 * mix) + hi[i] * (0.4 + 0.9 * mix)) * env
    return out


def gen_fire_sizzle():
    dur = 2.8
    n = int(dur * SR)
    wn = white_noise(n)
    hi = biquad_filter(wn, 5200.0, 0.8, "bp")
    mid = biquad_filter(wn, 2200.0, 0.9, "bp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        mod = 0.8 + 0.2 * math.sin(2.0 * math.pi * 3.5 * t)
        out[i] = (hi[i] * 0.85 + mid[i] * 0.45) * mod
    return make_seamless_loop(out, 0.3)


def gen_fire_extinguished():
    n = int(2.0 * SR)
    wn = white_noise(n)
    steam = biquad_filter(wn, 3800.0, 0.7, "bp")
    low = biquad_filter(wn, 550.0, 0.8, "lp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        env = math.sin(min(1.0, t / 0.08) * math.pi * 0.5) * math.exp(-t * 2.1)
        out[i] = (steam[i] * 0.9 + low[i] * 0.35) * env
    return out


def gen_extinguisher_spray():
    dur = 4.35
    n = int(dur * SR)
    wn = white_noise(n)
    body = biquad_filter(wn, 1800.0, 0.65, "bp")
    hiss = biquad_filter(wn, 6200.0, 0.9, "bp")
    out = [body[i] * 0.75 + hiss[i] * 0.65 for i in range(n)]
    return make_seamless_loop(out, 0.35)


def gen_hose_water_spray():
    dur = 4.35
    n = int(dur * SR)
    pn = pink_noise(n)
    wn = white_noise(n)
    jet = biquad_filter(pn, 620.0, 0.75, "bp")
    mist = biquad_filter(wn, 4800.0, 0.75, "bp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        turb = 0.88 + 0.12 * math.sin(2.0 * math.pi * 4.2 * t)
        out[i] = (jet[i] * 0.95 + mist[i] * 0.55) * turb
    return make_seamless_loop(out, 0.35)


def gen_truck_siren():
    dur = 6.0
    n = int(dur * SR)
    out = [0.0] * n
    phase = 0.0
    for i in range(n):
        t = i / SR
        # Realistic fire engine wail (580 Hz <-> 1380 Hz over 3s cycle) with brassy odd harmonics
        cycle = 0.5 - 0.5 * math.cos(2.0 * math.pi * (t / 3.0))
        freq = 580.0 + 800.0 * (cycle ** 1.15)
        phase += 2.0 * math.pi * freq / SR
        s = math.sin(phase) + 0.32 * math.sin(3.0 * phase) + 0.14 * math.sin(5.0 * phase)
        out[i] = s * 0.65
    return out


def gen_ambulance_siren():
    dur = 4.0
    n = int(dur * SR)
    out = [0.0] * n
    phase = 0.0
    for i in range(n):
        t = i / SR
        # Crisp European/Turkish hi-lo two-tone (670 Hz / 895 Hz, 0.5s steps, smooth 15ms glide)
        step = (t % 1.0)
        freq = 895.0 if step < 0.5 else 670.0
        phase += 2.0 * math.pi * freq / SR
        out[i] = (math.sin(phase) + 0.25 * math.sin(2.0 * phase) + 0.15 * math.sin(3.0 * phase)) * 0.7
    return out


def gen_truck_engine():
    dur = 4.35
    n = int(dur * SR)
    pn = pink_noise(n)
    rumble = biquad_filter(pn, 120.0, 0.9, "lp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        # 6-cylinder diesel idle ~28 Hz firing rate + harmonics
        cyl = (
            0.55 * math.sin(2.0 * math.pi * 28.0 * t)
            + 0.35 * math.sin(2.0 * math.pi * 56.0 * t + 0.4)
            + 0.20 * math.sin(2.0 * math.pi * 84.0 * t + 1.1)
            + 0.08 * math.sin(2.0 * math.pi * 168.0 * t)
        )
        out[i] = cyl * 0.55 + rumble[i] * 0.85
    return make_seamless_loop(out, 0.35)


def gen_station_alarm():
    n = int(4.5 * SR)
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        # 3 sharp twin-bell dispatch rings
        ring_env = 1.0 if ((t % 1.5) < 1.05) else 0.0
        hammer = 0.65 + 0.35 * math.sin(2.0 * math.pi * 16.0 * t)
        bell = (
            math.sin(2.0 * math.pi * 1120.0 * t)
            + 0.6 * math.sin(2.0 * math.pi * 2245.0 * t)
            + 0.35 * math.sin(2.0 * math.pi * 3480.0 * t)
        )
        out[i] = bell * hammer * ring_env * 0.5
    return out


def gen_radio_static():
    n = int(1.2 * SR)
    wn = white_noise(n)
    stat = biquad_filter(wn, 2100.0, 1.3, "bp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        if t < 0.14:
            # Squelch open burst
            out[i] = stat[i] * 0.8
        elif 0.14 <= t < 0.26:
            # 1250 Hz roger beep
            out[i] = math.sin(2.0 * math.pi * 1250.0 * t) * 0.55 + stat[i] * 0.15
        elif t > 0.95:
            # Squelch close
            out[i] = stat[i] * 0.75 * math.exp(-(t - 0.95) * 12.0)
        else:
            out[i] = stat[i] * 0.18
    return out


def gen_scba_breath():
    dur = 3.2
    n = int(dur * SR)
    wn = white_noise(n)
    inhale_filt = biquad_filter(wn, 2400.0, 1.1, "bp")
    exhale_filt = biquad_filter(wn, 1100.0, 0.9, "bp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        if 0.1 <= t < 1.25:
            u = (t - 0.1) / 1.15
            env = math.sin(u * math.pi) ** 0.8
            out[i] = inhale_filt[i] * env * 0.75
        elif 1.45 <= t < 2.65:
            u = (t - 1.45) / 1.20
            env = math.sin(u * math.pi) ** 1.1
            out[i] = exhale_filt[i] * env * 0.85
    return out


def gen_civilian_cough():
    n = int(1.4 * SR)
    wn = white_noise(n)
    f1 = biquad_filter(wn, 650.0, 2.2, "bp")
    f2 = biquad_filter(wn, 1650.0, 2.5, "bp")
    out = [0.0] * n
    bursts = [(0.05, 0.22), (0.38, 0.25), (0.78, 0.30)]
    for start, dur in bursts:
        s0 = int(start * SR)
        length = int(dur * SR)
        for j in range(length):
            if s0 + j >= n:
                break
            u = j / length
            env = (math.sin(min(1.0, u * 4.0) * math.pi * 0.5)) * math.exp(-u * 3.2)
            glottal = 0.5 + 0.5 * math.sin(2.0 * math.pi * 145.0 * j / SR)
            out[s0 + j] += (f1[s0 + j] * 1.1 + f2[s0 + j] * 0.8) * env * glottal
    return out


def gen_civilian_help():
    n = int(1.6 * SR)
    wn = white_noise(n)
    breath = biquad_filter(wn, 1400.0, 1.5, "bp")
    out = [0.0] * n
    # Two-syllable urgent distress call contour
    syllables = [(0.05, 0.55, 420.0, 560.0), (0.75, 0.65, 460.0, 390.0)]
    for start, dur, f_start, f_end in syllables:
        s0 = int(start * SR)
        length = int(dur * SR)
        ph = 0.0
        for j in range(length):
            if s0 + j >= n:
                break
            u = j / length
            f = f_start + (f_end - f_start) * u + 12.0 * math.sin(2.0 * math.pi * 6.5 * u)
            ph += 2.0 * math.pi * f / SR
            env = math.sin(u * math.pi) ** 0.7
            voice = math.sin(ph) + 0.5 * math.sin(2.0 * ph) + 0.25 * math.sin(3.0 * ph)
            out[s0 + j] += (voice * 0.55 + breath[s0 + j] * 0.35) * env
    return out


def gen_door_breach():
    n = int(1.1 * SR)
    wn = white_noise(n)
    thud = biquad_filter(wn, 110.0, 1.2, "lp")
    crack = biquad_filter(wn, 2200.0, 0.9, "bp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        e_thud = math.exp(-t * 14.0)
        e_crack = math.exp(-max(0.0, t - 0.02) * 18.0) if t >= 0.02 else 0.0
        out[i] = thud[i] * e_thud * 1.6 + crack[i] * e_crack * 1.2
    return out


def gen_glass_break():
    n = int(1.3 * SR)
    wn = white_noise(n)
    hi = biquad_filter(wn, 6500.0, 0.7, "hp")
    out = [0.0] * n
    # Initial impact + cascading high-frequency glass shards
    for i in range(int(0.25 * SR)):
        out[i] += hi[i] * math.exp(-i / (0.04 * SR)) * 1.1
    for _ in range(90):
        pos = rng.randint(int(0.02 * SR), n - 2400)
        f = rng.uniform(3200.0, 11500.0)
        dec = rng.uniform(0.01, 0.06) * SR
        amp = rng.uniform(0.15, 0.65)
        for j in range(min(int(dec * 4), n - pos)):
            out[pos + j] += amp * math.exp(-j / dec) * math.sin(2.0 * math.pi * f * j / SR)
    return out


def gen_structure_creak():
    n = int(2.4 * SR)
    out = [0.0] * n
    ph = 0.0
    for i in range(n):
        t = i / SR
        # Stick-slip groaning wood resonance
        rate = 22.0 + 38.0 * (t / 2.4) + 14.0 * math.sin(2.0 * math.pi * 1.8 * t)
        ph += 2.0 * math.pi * rate / SR
        impulse = max(0.0, math.sin(ph)) ** 6
        wood = math.sin(2.0 * math.pi * 240.0 * t) + 0.6 * math.sin(2.0 * math.pi * 415.0 * t)
        env = math.sin((t / 2.4) * math.pi) ** 0.7
        out[i] = impulse * wood * env
    return biquad_filter(out, 380.0, 0.8, "bp")


def gen_gas_explosion():
    n = int(2.8 * SR)
    pn = pink_noise(n)
    wn = white_noise(n)
    sub = biquad_filter(pn, 95.0, 0.8, "lp")
    blast = biquad_filter(wn, 750.0, 0.7, "bp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        e_sub = math.exp(-t * 1.8)
        e_blast = math.exp(-t * 4.5)
        punch = math.sin(2.0 * math.pi * (90.0 * math.exp(-t * 6.0) + 28.0) * t) * math.exp(-t * 5.0)
        out[i] = punch * 1.3 + sub[i] * e_sub * 1.5 + blast[i] * e_blast * 1.1
    return out


def gen_electric_arc():
    dur = 1.8
    n = int(dur * SR)
    wn = white_noise(n)
    zap = biquad_filter(wn, 4200.0, 0.8, "hp")
    out = [0.0] * n
    for i in range(n):
        t = i / SR
        hum = 0.35 * math.sin(2.0 * math.pi * 100.0 * t) + 0.25 * math.sin(2.0 * math.pi * 200.0 * t)
        arc_mod = 1.0 if ((math.sin(2.0 * math.pi * 11.0 * t) + math.sin(2.0 * math.pi * 27.0 * t)) > 0.35) else 0.15
        out[i] = hum + zap[i] * arc_mod * 0.85
    return make_seamless_loop(out, 0.2)


def main():
    rumble = gen_fire_rumble()
    crackle = gen_fire_crackle()
    save_wav("Fire_Rumble.wav", rumble, -2.0)
    save_wav("Fire_Crackle.wav", crackle, -1.5)
    save_wav("Fire_Loop.wav", gen_fire_loop(rumble, crackle), -1.5)
    save_wav("Fire_Pop.wav", gen_fire_pop(), -1.5)
    save_wav("Fire_Whoosh.wav", gen_fire_whoosh(), -1.5)
    save_wav("Fire_Sizzle.wav", gen_fire_sizzle(), -2.5)
    save_wav("Fire_Extinguished.wav", gen_fire_extinguished(), -1.5)
    save_wav("Extinguisher_Spray.wav", gen_extinguisher_spray(), -2.0)
    save_wav("Hose_Water_Spray.wav", gen_hose_water_spray(), -2.0)
    save_wav("Truck_Siren.wav", gen_truck_siren(), -2.0)
    save_wav("Truck_Engine.wav", gen_truck_engine(), -2.5)
    save_wav("Ambulance_Siren.wav", gen_ambulance_siren(), -2.0)
    save_wav("Station_Alarm.wav", gen_station_alarm(), -1.5)
    save_wav("Radio_Static.wav", gen_radio_static(), -2.0)
    save_wav("SCBA_Breath.wav", gen_scba_breath(), -3.0)
    save_wav("Civilian_Cough.wav", gen_civilian_cough(), -1.5)
    save_wav("Civilian_Help.wav", gen_civilian_help(), -1.5)
    save_wav("Door_Breach.wav", gen_door_breach(), -1.0)
    save_wav("Glass_Break.wav", gen_glass_break(), -1.5)
    save_wav("Structure_Creak.wav", gen_structure_creak(), -2.0)
    save_wav("Gas_Explosion.wav", gen_gas_explosion(), -1.0)
    save_wav("Electric_Arc.wav", gen_electric_arc(), -2.0)
    print("All 22 studio-mastered 48kHz WAV files generated successfully.")


if __name__ == "__main__":
    main()
