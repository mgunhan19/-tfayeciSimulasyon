with open(r'Content\ThirdPerson\Blueprints\BP_ThirdPersonCharacter.uasset', 'rb') as f:
    data = f.read()

import re
names = re.findall(b'([A-Za-z0-9_]+Character)', data)
print(set(n.decode('latin1') for n in names))
