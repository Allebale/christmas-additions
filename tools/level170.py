# Level 170 from 169 (Dec 19, Allebale): the Workshop's crane out; the 100-coin and red coin Shines of the Workshop and the
# Ice Cave were at 0 300 20000, outside both: by the Workshop's start and the Ice Cave's episode Shine; the red coin ones named
# "Red coin Shine" (the mod brings it to Mario); the level needs Christmas Additions 1.17.0, First Person and FLUDD Weapons
import json, sys
L = json.load(open(sys.argv[1]))
spot = {"Santa's Workshop": {'coins100': [-300, 150, 6200], 'redcoins': [300, 150, 6200]},
        'Ice Cave': {'coins100': [-5919, 0, 4496], 'redcoins': [-5319, 0, 4496]}}
n = 0
for s in L['sublevels']:
    if s['name'] not in spot: continue
    lists = [s.get('added') or []] + [e.get('added') or [] for e in s['episodes']]
    for lst in lists:
        for a in list(lst):
            if s['name'] == "Santa's Workshop" and a.get('type') == 'CraneRotY': lst.remove(a); n += 1
            if a.get('type') == 'Shine' and a.get('appear') in spot[s['name']]:
                a['transform']['position'] = spot[s['name']][a['appear']]
                if a['appear'] == 'redcoins': a['name'] = 'Red coin Shine'
                n += 1
print('changed', n)
L['requires'] = [{'id': 'christmas-additions', 'name': 'Christmas Additions', 'version': '1.17.0'},
                 {'id': 'first-person', 'name': 'First Person', 'version': '1.3.2'},
                 {'id': 'fludd-weapons', 'name': 'FLUDD Weapons', 'version': '1.4.2'}]
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
