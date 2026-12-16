import os
import wave
import math
import random
import struct

audio_dir = r"Content\FireSimulation\Audio"
os.makedirs(audio_dir, exist_ok=True)
SAMPLE_RATE = 44100

def write_wav(filename, samples, sample_rate=SAMPLE_RATE):
    filepath = os.path.join(audio_dir, filename)
    with wave.open(filepath, 'w') as wf:
        wf.setnchannels(1)        # Mono
        wf.setsampwidth(2)        # 16-bit
        wf.setframerate(sample_rate)
        
        # Clip and pack to 16-bit signed PCM
        raw_bytes = bytearray()
        for s in samples:
            s_clamped = max(-1.0, min(1.0, s))
            val = int(s_clamped * 32767.0)
            raw_bytes.extend(struct.pack('<h', val))
        wf.writeframes(raw_bytes)
    print(f"Generated {filename} ({len(samples)/sample_rate:.2f}s, {len(raw_bytes)} bytes)")

# 1. FIRE LOOP (Ateş Sesi - Uğultu + Çatırtı & Çıtırtı)
duration = 4.0
num_samples = int(duration * SAMPLE_RATE)
fire_samples = [0.0] * num_samples
# Low-pass brownian noise filter
brown = 0.0
for i in range(num_samples):
    white = random.uniform(-1.0, 1.0)
    brown = (brown * 0.95) + (white * 0.05)
    
    # Rhythmic fire breathing (flame luffing)
    t = i / SAMPLE_RATE
    breath = 0.7 + 0.3 * math.sin(2.0 * math.pi * 2.2 * t)
    
    # Ambient roar
    sample = brown * 1.8 * breath
    
    # Random crackles & pops
    if random.random() < 0.003:
        # Sharp wood pop
        pop_amp = random.uniform(0.4, 0.9)
        sample += pop_amp
    
    fire_samples[i] = sample * 0.65

write_wav("Fire_Loop.wav", fire_samples)

# 2. EXTINGUISHER SPRAY (Püskürtme Sesi - Yüksek Basınçlı Köpük & Gaz Hışırtısı)
duration = 3.0
num_samples = int(duration * SAMPLE_RATE)
spray_samples = [0.0] * num_samples
hiss1 = 0.0
hiss2 = 0.0
for i in range(num_samples):
    white = random.uniform(-1.0, 1.0)
    # Bandpass around 2-6 kHz
    hiss1 = (hiss1 * 0.7) + (white * 0.3)
    hiss2 = (hiss2 * 0.4) + (white * 0.6)
    
    # Modulated rush
    t = i / SAMPLE_RATE
    rush = 0.85 + 0.15 * math.sin(2.0 * math.pi * 8.0 * t)
    sample = (hiss1 * 0.5 + hiss2 * 0.5) * rush
    spray_samples[i] = sample * 0.75

write_wav("Extinguisher_Spray.wav", spray_samples)

# 3. FIRE SIZZLE (Ateşe Köpük Çarpma & Buharlaşma Cızırtısı)
duration = 2.0
num_samples = int(duration * SAMPLE_RATE)
sizzle_samples = [0.0] * num_samples
last_s = 0.0
for i in range(num_samples):
    white = random.uniform(-1.0, 1.0)
    # High frequency sizzle
    s = white - last_s
    last_s = white
    
    t = i / SAMPLE_RATE
    # Boiling/sizzling pulse
    bubble = 0.6 + 0.4 * random.random()
    sizzle_samples[i] = s * bubble * 0.6

write_wav("Fire_Sizzle.wav", sizzle_samples)

# 4. FIRE EXTINGUISHED (Yangının Tamamen Sönme Sesi - Son Buhar Pufu)
duration = 1.8
num_samples = int(duration * SAMPLE_RATE)
ext_samples = [0.0] * num_samples
for i in range(num_samples):
    t = i / SAMPLE_RATE
    # Decay envelope: starts strong, quickly dissipates
    decay = math.exp(-2.5 * t)
    white = random.uniform(-1.0, 1.0)
    ext_samples[i] = white * decay * 0.8

write_wav("Fire_Extinguished.wav", ext_samples)

# 5. AMBULANCE SIREN (Ambulans Acil Durum Sireni)
duration = 4.0
num_samples = int(duration * SAMPLE_RATE)
siren_samples = [0.0] * num_samples
phase = 0.0
for i in range(num_samples):
    t = i / SAMPLE_RATE
    # Siren pitch sweeps between 650 Hz and 1050 Hz every 1.5 seconds
    mod = 0.5 + 0.5 * math.sin(2.0 * math.pi * (1.0 / 1.5) * t)
    freq = 650.0 + mod * 400.0
    
    phase += (2.0 * math.pi * freq) / SAMPLE_RATE
    # Sine wave with a tiny bit of harmonic rich square warmth
    sine_val = math.sin(phase)
    harmonic = math.sin(phase * 2.0) * 0.2
    siren_samples[i] = (sine_val + harmonic) * 0.5

write_wav("Ambulance_Siren.wav", siren_samples)
print("All audio files generated successfully!")
