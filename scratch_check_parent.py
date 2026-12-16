with open(r'Content\ThirdPerson\Blueprints\BP_ThirdPersonCharacter.uasset', 'rb') as f:
    data = f.read()

import re
matches = re.findall(b'/[A-Za-z0-9_/]+', data)
for m in sorted(set(matches)):
    if b'Script' in m or b'Character' in m:
        print(m.decode('latin1'))
