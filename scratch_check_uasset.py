import os

# Let's inspect the bounding box or vertices from uasset
def find_floats_in_uasset(path):
    with open(path, 'rb') as f:
        data = f.read()
    # Search for FBox or FVector bounds
    print(f"File {os.path.basename(path)} size: {len(data)}")

for name in ['body.uasset', 'wheel_frontLeft.uasset', 'wheel_frontRight.uasset']:
    p = os.path.join(r'Content\FireSimulation\Environment\FBX', name)
    find_floats_in_uasset(p)
