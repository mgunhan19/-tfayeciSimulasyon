import wave
import struct
import math

sample_rate = 44100
duration = 6.0 # 6 seconds seamless loop
num_samples = int(sample_rate * duration)

output_path = r"c:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Audio\Truck_Siren.wav"

with wave.open(output_path, 'w') as wav:
    wav.setnchannels(1)
    wav.setsampwidth(2)
    wav.setframerate(sample_rate)
    
    samples = []
    phase_siren = 0.0
    phase_engine = 0.0
    
    for i in range(num_samples):
        t = i / sample_rate
        
        # 1. Fire Truck Wail Siren: smoothly sweeping from 480 Hz to 1100 Hz over a 4.0s cycle
        wail_phase = (math.sin(2.0 * math.pi * t / 3.0) + 1.0) * 0.5 # 0 to 1
        siren_freq = 460.0 + wail_phase * 680.0 # 460Hz to 1140Hz
        phase_siren += 2.0 * math.pi * siren_freq / sample_rate
        
        # Dual-tone European/US fire engine siren
        siren_val = math.sin(phase_siren) * 0.65
        siren_val += math.sin(phase_siren * 2.0) * 0.15 # 2nd harmonic
        
        # 2. Heavy diesel engine rumble (60Hz fundamental with low harmonics)
        phase_engine += 2.0 * math.pi * 58.0 / sample_rate
        engine_val = math.sin(phase_engine) * 0.25 + math.sin(phase_engine * 2.0) * 0.12 + (math.sin(phase_engine * 0.5) * 0.08)
        
        total_val = siren_val * 0.8 + engine_val * 0.35
        sample_val = int(max(-32767, min(32767, total_val * 32767)))
        samples.append(struct.pack('<h', sample_val))
        
    wav.writeframes(b''.join(samples))

print(f"Generated Truck_Siren.wav ({len(samples)} samples) at {output_path}")
