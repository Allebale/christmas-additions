# Level 162 from 161 (Dec 18, Allebale): Super Mario Bros' wardrobe off the corner it was wedged in (half in the start room's
# right wall, z 1120) and against that wall, facing into the room
import json, sys
L = json.load(open(sys.argv[1]))
smb = [s for s in L['sublevels'] if s['name'] == 'Super Mario Bros'][0]
n = 0
for lst in [smb['added']] + [e.get('added') or [] for e in smb['episodes']]:
    for o in lst:
        if o.get('name') == 'Wardrobe retro':
            o['transform']['position'] = [-47050, 11245, 1068]; o['transform']['rotation'] = [0, 180, 0]; n += 1
assert n >= 1
print('moved', n)
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
