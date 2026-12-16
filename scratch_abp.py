with open(r'Content\Characters\Mannequins\Anims\Unarmed\ABP_Unarmed.uasset', 'rb') as f:
    data = f.read()

import re
strings = set(re.findall(b'/[A-Za-z0-9_/]+', data))
for s in sorted(strings):
    if b'ABP_Unarmed' in s:
        print(s.decode('latin1'))

names = set(re.findall(b'ABP_Unarmed[A-Za-z0-9_]*', data))
print('Names found:', [n.decode('latin1') for n in names])
