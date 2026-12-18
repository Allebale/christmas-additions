# Level 169 from 168 (Dec 18, Allebale):
#  - the Ice Cave: the pads on its lower lake (flat faces at y -3980 in the not-solid decorations' unlit part 0) moved into the
#    solid floating crystals' unlit part 0 (the same picture); its out-of-bounds plane at y -4000 water now (the stage's
#    "Freezing water" makes it hurt), a floor for it at y -6500 in the cavern's part
#  - episodes 6 and 7 swapped (Super Mario Bros, the time device, now 6; The Red Coins 7), in the episode list, every
#    sublevel's versions and the pieces' episode lists
import json, sys, base64, numpy as np
L = json.load(open(sys.argv[1]))
def arr(p, k, dt, w): return np.frombuffer(base64.b64decode(p[k]), dt).reshape(-1, w).copy()
def put(p, k, a): p[k] = base64.b64encode(np.ascontiguousarray(a).tobytes()).decode()
ice = [s for s in L['sublevels'] if s['name'] == 'Ice Cave'][0]
M = {m['id']: m for m in ice['models']}
piece = {p['uid']: p for p in ice['pieces']}
DEC = M[piece['ic-deco']['ref']]['parts'][0]; ICE = M[piece['ic-ice']['ref']]['parts'][0]
SHELL = M[piece['ic-shell']['ref']]['parts'][0]
D = {k: arr(DEC, k, dt, w) for k, dt, w in (('position', '<f4', 3), ('normal', '<f4', 3), ('uv', '<f4', 2), ('color', 'u1', 4))}
DI = arr(DEC, 'index', '<u4', 3)
T = D['position'][DI]
n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); up = n[:, 1] / np.maximum(np.linalg.norm(n, axis=1), 1e-9)
cy = T[:, :, 1].mean(1)
pads = (np.abs(up) > 0.95) & (cy > -3990) & (cy < -3970)
print('pad triangles', int(pads.sum()))
E_ = {k: arr(ICE, k, dt, w) for k, dt, w in (('position', '<f4', 3), ('normal', '<f4', 3), ('uv', '<f4', 2), ('color', 'u1', 4))}
EI = arr(ICE, 'index', '<u4', 3)
used = np.unique(DI[pads]); remap = {int(v): len(E_['position']) + i for i, v in enumerate(used)}
for k in E_:
    E_[k] = np.concatenate([E_[k], D[k][used]])
    put(ICE, k, E_[k])
newI = np.vectorize(lambda v: remap[int(v)])(DI[pads]).astype('<u4')
put(ICE, 'index', np.concatenate([EI, newI]).astype('<u4'))
put(DEC, 'index', DI[~pads].astype('<u4'))
# the abyss is water now
ab = piece['ic-abyss']; ab['ground'] = 'water'; ab['label'] = 'Ice Cave: the lower lake (water, freezing)'
M[ab['ref']]['label'] = 'Ice Cave: the lower lake (water, freezing)'
# a floor under it
S = {k: arr(SHELL, k, dt, w) for k, dt, w in (('position', '<f4', 3), ('normal', '<f4', 3), ('uv', '<f4', 2), ('color', 'u1', 4))}
SI = arr(SHELL, 'index', '<u4', 3)
b = len(S['position']); Y = -6500.0
S['position'] = np.concatenate([S['position'], np.array([[-19000, Y, -16000], [19000, Y, -16000], [19000, Y, 16000], [-19000, Y, 16000]], '<f4')])
S['normal'] = np.concatenate([S['normal'], np.array([[0, 1, 0]] * 4, '<f4')])
S['uv'] = np.concatenate([S['uv'], np.array([[0, 0], [40, 0], [40, 34], [0, 34]], '<f4')])
S['color'] = np.concatenate([S['color'], np.array([[60, 70, 90, 255]] * 4, 'u1')])
for k in S: put(SHELL, k, S[k])
put(SHELL, 'index', np.concatenate([SI, np.array([[b, b + 2, b + 1], [b, b + 3, b + 2]], '<u4')]).astype('<u4'))
# episodes 6 and 7 swapped
A, B = 5, 6
L['episodes'][A], L['episodes'][B] = L['episodes'][B], L['episodes'][A]
for s in L['sublevels']:
    if len(s.get('episodes') or []) > B:
        s['episodes'][A], s['episodes'][B] = s['episodes'][B], s['episodes'][A]
def swapEps(pieces):
    for p in pieces:
        if isinstance(p.get('episodes'), list):
            p['episodes'] = sorted(B if e == A else A if e == B else e for e in p['episodes'])
swapEps(L['pieces'])
for s in L['sublevels']: swapEps(s.get('pieces') or [])
print('episodes', [(e['name'], e.get('shine')) for e in L['episodes']])
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
