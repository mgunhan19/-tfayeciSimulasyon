with open(r'Content\Characters\Mannequins\Meshes\SKM_Quinn_Simple.uasset', 'rb') as f:
    d1 = f.read()

with open(r'Content\Characters\Mannequins\Anims\Unarmed\ABP_Unarmed.uasset', 'rb') as f:
    d2 = f.read()

import re
print("SKM_Quinn_Simple Skeleton references:")
for s in sorted(set(re.findall(b'/[A-Za-z0-9_/]+', d1))):
    if b'Skel' in s or b'SK_' in s:
        print(" ", s.decode('latin1'))

print("ABP_Unarmed Skeleton references:")
for s in sorted(set(re.findall(b'/[A-Za-z0-9_/]+', d2))):
    if b'Skel' in s or b'SK_' in s:
        print(" ", s.decode('latin1'))
