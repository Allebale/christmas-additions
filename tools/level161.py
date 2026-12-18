# Level 161 from 160 (Dec 18): the main stage's wardrobe marker turned 180, the way it stands (its wall's), as the mod now
# keeps a marker's own turn unless a wall it nearly backs onto squares it up
import json, sys
L = json.load(open(sys.argv[1]))
n = 0
for lst in [L['added']] + [e.get('added') or [] for e in L['episodes']]:
    for o in lst:
        if o.get('name') == 'Wardrobe':
            o['transform']['rotation'] = [0, 180, 0]; n += 1
assert n >= 1
print('wardrobes turned', n)
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
