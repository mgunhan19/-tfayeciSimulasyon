import wave
import struct
import math

sample_rate = 44100
duration = 4.5 # 4.5 seconds
num_samples = int(sample_rate * duration)

output_path = r"c:\Users\mgunh\Desktop\Simulasyon_game\Content\FireSimulation\Audio\Station_Alarm.wav"

with wave.open(output_path, 'w') as wav:
    wav.setnchannels(1)
    wav.setsampwidth(2)
    wav.setframerate(sample_rate)
    
    samples = []
    for i in range(num_samples):
        t = i / sample_rate
        
        # Structure:
        # 0.0 - 1.2s: Two-tone alert chime (Hi 880Hz, Lo 660Hz)
        # 1.2 - 4.5s: Urgent pulsed electronic fire station alarm klaxon (alternating 980Hz and 740Hz every 0.18s)
        if t < 0.6:
            freq = 880.0
            env = math.exp(-t * 2.0)
            val = math.sin(2.0 * math.pi * freq * t) * env * 0.7
        elif t < 1.2:
            t_sub = t - 0.6
            freq = 660.0
            env = math.exp(-t_sub * 2.0)
            val = math.sin(2.0 * math.pi * freq * t) * env * 0.75
        else:
            # Pulsing alarm siren
            cycle_t = (t - 1.2) % 0.36
            freq = 980.0 if cycle_t < 0.18 else 740.0
            # slight vibrato
            freq += math.sin(2.0 * math.pi * 12.0 * t) * 35.0
            # sharp beep envelope with brief pause
            beep_env = 1.0 if (cycle_t < 0.16 or (cycle_t >= 0.18 and cycle_t < 0.34)) else 0.05
            val = math.sin(2.0 * math.pi * freq * t) * beep_env * 0.65
            # add harmonic for piercing alarm
            val += math.sin(4.0 * math.pi * freq * t) * beep_env * 0.2
        
        sample_val = int(max(-32767, min(32767, val * 32767)))
        samples.append(struct.pack('<h', sample_val))
        
    wav.writeframes(b''.join(samples))

print(f"Generated Station_Alarm.wav ({len(samples)} samples) at {output_path}")
