# Level 163 from 162 (Dec 18, Allebale): the Ice Cave's own music: a "Music icecave" box (and its corner) round the whole
# sublevel, in every version of it, so music/icecave.ogg (Allebale's "Silver Bells at Dawn") plays there
import json, sys, copy, base64, struct
L = json.load(open(sys.argv[1]))
ws = [s for s in L['sublevels'] if s['name'] == "Santa's Workshop"][0]
tpl = [o for o in ws['added'] if o.get('name') == 'Music workshop'][0]
ice = [s for s in L['sublevels'] if s['name'] == 'Ice Cave'][0]
lo = [1e9] * 3; hi = [-1e9] * 3
for m in ice['models']:
    for p in m['parts']:
        b = base64.b64decode(p['position'])
        for i in range(0, len(b), 12):
            v = struct.unpack_from('<3f', b, i)
            for k in range(3): lo[k] = min(lo[k], v[k]); hi[k] = max(hi[k], v[k])
lo = [round(x - 2000) for x in lo]; hi = [round(x + 2000) for x in hi]
print('box', lo, hi)
n = 0
for li, lst in enumerate([ice['added']] + [e['added'] for e in ice['episodes'] if e.get('added')]):
    assert not any((o.get('name') or '').startswith('Music') for o in lst)
    for k, (name, at) in enumerate((('Music icecave', lo), ('Music icecave corner', hi))):
        o = copy.deepcopy(tpl); o['uid'] = 'ice163-%d-%d' % (li, k); o['name'] = name
        o['transform'] = {'position': at, 'rotation': [0, 0, 0], 'scale': [1, 1, 1]}
        lst.append(o); n += 1
print('markers', n)
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
