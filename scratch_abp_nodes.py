with open(r'Content\Characters\Mannequins\Anims\Unarmed\ABP_Unarmed.uasset', 'rb') as f:
    data = f.read()

import re
nodes = set(re.findall(b'K2Node_[A-Za-z0-9_]+', data))
for n in sorted(nodes):
    print(n.decode('latin1'))

funcs = set(re.findall(b'CallFunc_[A-Za-z0-9_]+', data))
for fn in sorted(funcs):
    print(fn.decode('latin1'))
