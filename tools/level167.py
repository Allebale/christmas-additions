# Level 167 from Allebale's 166 (Dec 18): the Ice Cave's Sunshine enemies (level 160's Strollin' Stus, Electrokoopas and
# Boos) taken out; Christmas Additions' own instead in every version: 8 gingerbread men and 5 more bauble Bob-ombs on
# the lake's shore and the two big islands (floors checked: level164-icecoins.json's spots and 160's)
import json, sys, copy, math
L = json.load(open(sys.argv[1])); ring = [p for p in json.load(open(sys.argv[3])) if p[1] == 800]
ice = [s for s in L['sublevels'] if s['name'] == 'Ice Cave'][0]
lists = [ice['added']] + [e['added'] for e in ice['episodes'] if e.get('added')]
tpl = [o for o in ice['added'] if o.get('name') == 'Bauble 1'][0]
def nearest(x, z): return min(ring, key=lambda p: math.hypot(p[0] - x, p[2] - z))
GINGER = [(-2000, 800, -6100), (1100, 800, -2500), (-4900, 800, -1300), (8200, 1600, -1500), (8600, 1600, 0),
          (-6800, -2800, 2600), (-7800, -2800, 5200), tuple(nearest(-2000, 150))]
BAUBLE = [(7500, 1600, 500), (-8000, -2800, 4000), tuple(nearest(-5150, -3000)), tuple(nearest(1150, -3600)), tuple(nearest(-4230, -5230))]
removed = 0
for li, lst in enumerate(lists):
    before = len(lst); lst[:] = [o for o in lst if not o['uid'].startswith('ice160-')]; removed += before - len(lst)
    for k, (kind, pts, first) in enumerate((('Gingerbread', GINGER, 1), ('Bauble', BAUBLE, 4))):
        for j, p in enumerate(pts):
            o = copy.deepcopy(tpl); o['uid'] = 'l167-%d-%s-%d' % (li, kind, j); o['name'] = '%s %d' % (kind, first + j)
            o['transform'] = {'position': [round(p[0]), round(p[1]), round(p[2])], 'rotation': [0, 0, 0], 'scale': [1, 1, 1]}
            lst.append(o)
print('removed', removed, 'versions', len(lists))
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
