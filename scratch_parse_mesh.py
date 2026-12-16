import struct

def parse_uasset_vertices(filepath):
    with open(filepath, 'rb') as f:
        data = f.read()
    
    # In UE5 static mesh packages, let's find float triplets that could be bounding box or vertices
    # Or search for FBoxSphereBounds: Origin (3 floats), BoxExtent (3 floats), SphereRadius (1 float) = 28 bytes
    print(f"=== {filepath} ===")
    print(f"Size: {len(data)} bytes")

parse_uasset_vertices(r"Content\FireSimulation\Environment\FBX\body.uasset")
parse_uasset_vertices(r"Content\FireSimulation\Environment\FBX\wheel_frontLeft.uasset")
parse_uasset_vertices(r"Content\FireSimulation\Environment\FBX\wheel_frontRight.uasset")
