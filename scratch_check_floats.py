import struct

with open(r'Content\FireSimulation\Environment\FBX\wheel_frontLeft.uasset', 'rb') as f:
    data = f.read()

# Let's unpack all 4-byte sequences and look for realistic coordinates
floats = []
for i in range(0, len(data) - 4, 4):
    val = struct.unpack('<f', data[i:i+4])[0]
    if 0.1 < abs(val) < 2000.0 and abs(val - round(val, 2)) < 0.01:
        floats.append(round(val, 2))

from collections import Counter
c = Counter(floats)
print("Top float values in wheel_frontLeft.uasset:")
for val, count in c.most_common(20):
    print(f"  {val}: {count}")
