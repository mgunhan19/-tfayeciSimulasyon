import struct

with open(r'Content\FireSimulation\Environment\FBX\body.uasset', 'rb') as f:
    data = f.read()

# Search for float numbers
for scale in [1.0, 10.0, 100.0]:
    w = 7.5 * scale
    h = 15.0 * scale
    l = 16.0 * scale
    w_bytes = struct.pack('<f', w)
    h_bytes = struct.pack('<f', h)
    l_bytes = struct.pack('<f', l)
    print(f"Scale {scale}:")
    print(f"  w={w}: count={data.count(w_bytes)}")
    print(f"  h={h}: count={data.count(h_bytes)}")
    print(f"  l={l}: count={data.count(l_bytes)}")
