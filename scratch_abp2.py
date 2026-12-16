with open(r'Content\Characters\Mannequins\Anims\Unarmed\ABP_Unarmed.uasset', 'rb') as f:
    data = f.read()

import re
# Find all property/variable names in ABP_Unarmed
names = set(re.findall(b'[a-zA-Z_][a-zA-Z0-9_]{3,30}', data))
interesting = []
for n in names:
    decoded = n.decode('latin1')
    if any(k in decoded.lower() for k in ['speed', 'vel', 'mov', 'fall', 'jump', 'ground', 'crouch', 'accel', 'state', 'dir', 'char']):
        interesting.append(decoded)
print('Interesting names in ABP_Unarmed:', sorted(interesting))
