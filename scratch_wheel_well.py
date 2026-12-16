with open(r'Content\FireSimulation\Environment\FBX\ambulance.fbx', 'r', encoding='utf-8', errors='ignore') as f:
    text = f.read()

import re
# Find vertices of body
geom_body = re.search(r'Geometry:\s*\d+,\s*"Geometry::",\s*"Mesh"\s*\{(.*?)\n\t\}', text, re.DOTALL)
if geom_body:
    v_match = re.search(r'Vertices:\s*\*(\d+)\s*\{\s*a:\s*([^\}]+)\}', geom_body.group(1))
    if v_match:
        vals = [float(x.strip()) for x in v_match.group(2).split(',') if x.strip()]
        xs = vals[0::3]
        ys = vals[1::3]
        zs = vals[2::3]
        
        # Near front wheel (Z ~ 10.1, Y ~ 3.0)
        front_pts = [(x, y, z) for x, y, z in zip(xs, ys, zs) if 8.0 < z < 12.0 and y < 6.0]
        print(f"Front wheel well vertices count: {len(front_pts)}")
        print("X coords around front wheel well:", sorted(set(round(p[0], 2) for p in front_pts)))
        print("Y coords around front wheel well:", sorted(set(round(p[1], 2) for p in front_pts)))
        print("Z coords around front wheel well:", sorted(set(round(p[2], 2) for p in front_pts)))
