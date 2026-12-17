# Level 159 from 158 (Allebale, Dec 17): snow caps that were half there (a face up with something over part of it, e.g. a
# board under a crate, a picnic table under its food: the whole face capped or none of it, by its middle) made again in
# squares, each square capped when nothing is over it; and snow on the rink's bench (episode model: 4 corners in its own
# white part 6)
import json, base64, io, math, sys, numpy as np
from PIL import Image
src, out = sys.argv[1], sys.argv[2]
L = json.load(open(src))
def arr(p, k, dt, w): return np.frombuffer(base64.b64decode(p[k]), dt).reshape(-1, w).copy()
def put(p, k, a): p[k] = base64.b64encode(np.ascontiguousarray(a).tobytes()).decode()
def tex(p): return np.asarray(Image.open(io.BytesIO(base64.b64decode(p['png']))).convert('RGB'), np.float32)
DEC = [m for m in L['models'] if m['label'] == 'Christmas Mountain decorations'][0]
NR = [m for m in L['models'] if m['label'].startswith('Not in the race')][0]
def basepiece(m):
    ps = [p for p in L['pieces'] if p.get('ref') == m['id'] and p.get('episodes') is None and not isinstance(p.get('group'), int)]
    return np.array(ps[0].get('position', [0, 0, 0]), np.float64) if len(ps) == 1 else None
doff = basepiece(DEC)
# everything drawn in every episode's place (for what is over a point), and the up faces of the all-episode models
allT = []; src_faces = []  # (model, part index, P world, I)
for m in L['models']:
    pcs = [p for p in L['pieces'] if p.get('ref') == m['id'] and not p.get('hidden') and not isinstance(p.get('group'), int)]
    for pc in pcs:
        o = np.array(pc.get('position', [0, 0, 0]), np.float64); yw = math.radians(pc.get('yaw') or 0); sc = pc.get('scale') or 1
        if abs(o[0]) > 50000: continue
        for pj, p in enumerate(m['parts']):
            if m is DEC and pj in (8, 24): continue  # (the snow itself is not over anything)
            P0 = arr(p, 'position', '<f4', 3).astype(np.float64); cy, sy = math.cos(yw), math.sin(yw)
            P = np.stack([(P0[:, 0]*cy + P0[:, 2]*sy)*sc, P0[:, 1]*sc, (-P0[:, 0]*sy + P0[:, 2]*cy)*sc], 1) + o
            allT.append(P[arr(p, 'index', '<u4', 3)])
    b = basepiece(m)
    if b is None: continue
    for pi, p in enumerate(m['parts']):
        if m is DEC and pi in (8, 24): continue
        src_faces.append((m, pi, arr(p, 'position', '<f4', 3).astype(np.float64) + b, arr(p, 'index', '<u4', 3), p))
allT = np.concatenate(allT); amn = allT.min(1); amx = allT.max(1); cell = 256.0; grid = {}
for i in range(len(allT)):
    for gx in range(int(amn[i, 0] // cell), int(amx[i, 0] // cell) + 1):
        for gz in range(int(amn[i, 2] // cell), int(amx[i, 2] // cell) + 1):
            grid.setdefault((gx, gz), []).append(i)
grid = {k: np.array(v) for k, v in grid.items()}
def covered(pt, margin=25):
    ids = grid.get((int(pt[0] // cell), int(pt[2] // cell)))
    if ids is None: return False
    t = allT[ids]; a, b, c = t[:, 0], t[:, 1], t[:, 2]
    d = (b[:, 2] - c[:, 2]) * (a[:, 0] - c[:, 0]) + (c[:, 0] - b[:, 0]) * (a[:, 2] - c[:, 2])
    okd = np.abs(d) > 1e-6; d = np.where(okd, d, 1)
    w0 = ((b[:, 2] - c[:, 2]) * (pt[0] - c[:, 0]) + (c[:, 0] - b[:, 0]) * (pt[2] - c[:, 2])) / d
    w1 = ((c[:, 2] - a[:, 2]) * (pt[0] - c[:, 0]) + (a[:, 0] - c[:, 0]) * (pt[2] - c[:, 2])) / d
    w2 = 1 - w0 - w1
    ins = okd & (w0 >= -1e-4) & (w1 >= -1e-4) & (w2 >= -1e-4)
    y = w0 * a[:, 1] + w1 * b[:, 1] + w2 * c[:, 1]
    return bool((ins & (y > pt[1] + margin)).any())
# the snow caps now (decorations part 8): each a source face's corners 4 up
p8 = DEC['parts'][8]
Q = arr(p8, 'position', '<f4', 3).astype(np.float64) + doff; QI = arr(p8, 'index', '<u4', 3)
K = lambda v: (int(round(v[0] * 4)), int(round(v[1] * 4)), int(round(v[2] * 4)))
qk = [K(v) for v in Q]
capOf = {}
for t, tri in enumerate(QI): capOf[frozenset(qk[i] for i in tri)] = t
SAM = [(a / 4, b / 4) for a in range(5) for b in range(5 - a)]  # 15 points over a triangle
redo = []   # (P, tri) faces to cap again in squares
drop = set()
nPart = 0
for m, pi, P, I, p in src_faces:
    if not len(I): continue
    T = P[I]; nn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); ln = np.linalg.norm(nn, axis=1); ok = ln > 1e-6
    ny = np.where(ok, nn[:, 1] / np.maximum(ln, 1e-9), 0)
    up = np.nonzero(ok & (ny > 0.55))[0]
    if not len(up): continue
    keys = [K(v + [0, 4, 0]) for v in P]
    capped = {}
    for t in up:
        k = frozenset(keys[i] for i in I[t])
        if k in capOf: capped[t] = capOf[k]
    if not capped: continue
    # the faces capped, and the up faces sharing an edge with one (a quad's other half)
    vt = {}
    for t in up:
        for i in I[t]: vt.setdefault(tuple(np.round(P[i], 2)), []).append(t)
    # (only a quad left half capped: a capped face and its uncapped twin across an edge, the same plane; both cut up)
    nU = nn / np.maximum(ln, 1e-9)[:, None]
    pairs_ = {}
    for t in capped:
        cnt = {}
        for i in I[t]:
            for u in vt.get(tuple(np.round(P[i], 2)), []): cnt[u] = cnt.get(u, 0) + 1
        twins = [u for u, c_ in cnt.items() if c_ >= 2 and u != t and u not in capped and np.dot(nU[u], nU[t]) > 0.999]
        if twins: pairs_[t] = [t] + twins
    # colour: no new snow on white (snow already) or ice
    tx = tex(p); th, tw = tx.shape[:2]; UVs = arr(p, 'uv', '<f4', 2); Cs = arr(p, 'color', 'u1', 4)[:, :3].astype(float)
    # each such quad: snow on both halves where little rests on it (a few points of 66 under something), else on neither
    # (a table with food on it, a board under a crate: bare)
    SAM2 = [(a / 10, b / 10) for a in range(11) for b in range(11 - a)]
    for t in pairs_:
        group = pairs_[t]
        cov = []
        for u in group:
            a_, b_, c_ = P[I[u]]
            cov += [covered(a_ + (b_ - a_) * x + (c_ - a_) * w, 3) for x, w in SAM2]
        frac = float(np.mean(cov))
        if frac <= 0.08:
            for u in group:
                if u not in capped: redo.append(P[I[u]]); nPart += 1
        else:
            for u in group:
                if u in capped: drop.add(capped[u])
print('faces capped again in squares', nPart, 'whole caps out', len(drop))
QI = np.array([tri for t, tri in enumerate(QI) if t not in drop], np.uint32).reshape(-1, 3)
PP = [arr(p8, 'position', '<f4', 3)]; NN = [arr(p8, 'normal', '<f4', 3)]; UU = [arr(p8, 'uv', '<f4', 2)]; CC = [arr(p8, 'color', 'u1', 4)]; II = [QI]
n0 = [len(PP[0])]; squares = 0
def split(t, depth): return [t]
for tri in redo:
    a_, b_, c_ = tri
    f = np.cross(b_ - a_, c_ - a_); f /= np.linalg.norm(f)
    pieces = split(tri, 0)
    if not pieces: continue
    vmap = {}; V = []; keep = []
    for q in pieces:
        row = []
        for v in q:
            k = tuple(np.round(v, 2))
            if k not in vmap: vmap[k] = len(V); V.append(v)
            row.append(vmap[k])
        keep.append(row)
    V = np.array(V); keep = np.array(keep); used = np.arange(len(V)); remap = used
    W = V[used] + [0, 4, 0] - doff; shade = 0.78 + 0.22 * max(0, f[1])
    PP.append(W.astype('<f4')); NN.append(np.repeat([f], len(used), 0).astype('<f4'))
    UU.append(np.stack([W[:, 0] / 100, W[:, 2] / 100], 1).astype('<f4'))
    CC.append(np.tile(np.array([238 * shade, 242 * shade, 250 * shade, 255]).clip(0, 255).astype('u1'), (len(used), 1)))
    II.append((remap[keep] + n0[0]).astype(np.uint32)); n0[0] += len(used); squares += len(keep)
print('new corners', n0[0] - len(PP[0]))
put(p8, 'position', np.concatenate(PP).astype('<f4')); put(p8, 'normal', np.concatenate(NN).astype('<f4'))
put(p8, 'uv', np.concatenate(UU).astype('<f4')); put(p8, 'color', np.concatenate(CC).astype('u1')); put(p8, 'index', np.concatenate(II).astype('<u4'))
print('snow squares', squares)
# ---- the rink's bench: its seat's top (part 0, faces up at y 170) capped 4 up in the model's own white part 6
b0 = NR['parts'][0]; P0 = arr(b0, 'position', '<f4', 3).astype(np.float64); I0 = arr(b0, 'index', '<u4', 3)
T0 = P0[I0]; n_ = np.cross(T0[:, 1] - T0[:, 0], T0[:, 2] - T0[:, 0]); n_ /= np.linalg.norm(n_, axis=1, keepdims=True)
seat = I0[(n_[:, 1] > 0.9) & (T0[:, :, 1].mean(1) > 160)]
used = np.unique(seat); remap = {int(v): i for i, v in enumerate(used)}
p6 = NR['parts'][6]
P6 = arr(p6, 'position', '<f4', 3); base6 = len(P6)
Vb = P0[used] + [0, 4, 0]
put(p6, 'position', np.concatenate([P6, Vb.astype('<f4')]).astype('<f4'))
put(p6, 'normal', np.concatenate([arr(p6, 'normal', '<f4', 3), np.tile([0, 1, 0], (len(used), 1)).astype('<f4')]).astype('<f4'))
put(p6, 'uv', np.concatenate([arr(p6, 'uv', '<f4', 2), np.stack([Vb[:, 0] / 100, Vb[:, 2] / 100], 1).astype('<f4')]).astype('<f4'))
put(p6, 'color', np.concatenate([arr(p6, 'color', 'u1', 4), np.full((len(used), 4), 255, 'u1')]).astype('u1'))
put(p6, 'index', np.concatenate([arr(p6, 'index', '<u4', 3), np.array([[remap[int(v)] + base6 for v in t] for t in seat], np.uint32)]).astype('<u4'))
print('bench seat faces', len(seat))
for m in (DEC, NR):
    m['triangles'] = int(sum(len(base64.b64decode(p['index'])) // 12 for p in m['parts']))
json.dump(L, open(out, 'w'))
