with open(r'Content\ThirdPerson\Blueprints\BP_ThirdPersonGameMode.uasset', 'rb') as f:
    data = f.read()

import re
strings = set(re.findall(b'/[A-Za-z0-9_/]+', data))
for s in sorted(strings):
    decoded = s.decode('latin1', errors='ignore')
    if any(k in decoded.lower() for k in ['character', 'pawn', 'fire', 'mode']):
        print(decoded)
