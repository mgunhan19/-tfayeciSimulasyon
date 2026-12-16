with open(r'Content\ThirdPerson\Blueprints\BP_ThirdPersonCharacter.uasset', 'rb') as f:
    data = f.read()

import re
# Find SuperStruct or parent class
print("Parent references in BP_ThirdPersonCharacter:")
for s in sorted(set(re.findall(b'/[A-Za-z0-9_/]+', data))):
    if b'Character' in s or b'Script' in s:
        print(" ", s.decode('latin1'))
