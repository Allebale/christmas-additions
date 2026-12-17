# Level 160 from 159 (Allebale, Dec 17): episode 4 named "The Ice Cave (Beta)"; more enemies in the Ice Cave (Strollin' Stus
# and Electrokoopas on the lake's shore and the two big islands, Circling Boos over the freezing lake and the south bowl),
# in every version of the cave, kept off the start's island and away from the elves
import json, sys, copy
src, out = sys.argv[1], sys.argv[2]
L = json.load(open(src))
old, new = 'The Ice Cave', 'The Ice Cave (Beta)'
assert L['episodes'][3]['name'] == old
L['episodes'][3]['name'] = new
for s in L['sublevels']:
    for e in s.get('episodes') or []:
        if e.get('name') == old: e['name'] = new
smb = [s for s in L['sublevels'] if s['name'] == 'Super Mario Bros'][0]
tpl = {}
for o in smb['added'] + [x for e in smb['episodes'] for x in e.get('added') or []]:
    tpl.setdefault(o['type'], o)
ice = [s for s in L['sublevels'] if s['name'] == 'Ice Cave'][0]
NEW = [  # type, x, y, z, yaw
    ('HamuKuri', -2000, 800, -6100, 0), ('HamuKuri', 1100, 800, -2500, 270), ('HamuKuri', -4900, 800, -1300, 90),
    ('LoopTelesa', -2000, 1500, -3000, 0),
    ('HamuKuri', 8200, 1600, -1500, 200), ('ElecNokonoko', 7500, 1600, 500, 180),
    ('HamuKuri', -6800, -2800, 2600, 45), ('HamuKuri', -7800, -2800, 5200, 135), ('ElecNokonoko', -8000, -2800, 4000, 90),
    ('LoopTelesa', 0, 1800, 7000, 0),
]
lists = [ice['added']] + [e['added'] for e in ice['episodes'] if e.get('added')]
for li, lst in enumerate(lists):
    for k, (t, x, y, z, yw) in enumerate(NEW):
        o = copy.deepcopy(tpl[t])
        o['uid'] = 'ice160-%d-%d' % (li, k)
        o['transform'] = {'position': [x, y, z], 'rotation': [0, yw, 0], 'scale': [1, 1, 1]}
        o.pop('name', None)
        lst.append(o)
print('versions', len(lists), 'each +', len(NEW))
json.dump(L, open(out, 'w'), separators=(',', ':'))
