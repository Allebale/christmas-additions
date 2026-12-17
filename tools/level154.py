# Level 154 from 153 (Allebale, Dec 17):
#  - the level's own straw Yule goat by the rink taken out (the mod draws it now, at a "Yule goat" marker in every episode,
#    and in episode 8 it is the one Krampus sets on fire); a hidden solid box where it stands (episodes 1-7)
#  - episode 8's Krampus by the rink's goat (not the plaza)
#  - Santa's Village's cabins: hidden thick walls 60 out and 60 in from their thin two-faced walls (Mario walked through them)
#  - snow on the tops of the village's things (trees, Santa, presents, tools, tables, sign, sleigh...), not solid, in the
#    decorations model's snow
import json, base64, copy, uuid, math, numpy as np, sys
src, out = sys.argv[1], sys.argv[2]
L = json.load(open(src))
def uid(): return 'k9-' + uuid.uuid4().hex[:10]
def arr(p, k, dt, w): return np.frombuffer(base64.b64decode(p[k]), dt).reshape(-1, w).copy()
def put(p, k, a): p[k] = base64.b64encode(np.ascontiguousarray(a).tobytes()).decode()
M = {m['label']: m for m in L['models']}
VIL = M['Christmas Mountain village and ramps']; DEC = M['Christmas Mountain decorations']
CAS = [m for m in L['models'] if m['label'].startswith("Santa's castle")][0]
HID = [m for m in L['models'] if m['label'].startswith('Hidden ground')][0]
def basepiece(m):
    ps = [p for p in L['pieces'] if p.get('ref') == m['id'] and p.get('episodes') is None and not isinstance(p.get('group'), int)]
    assert len(ps) == 1, m['label']; p = ps[0]
    assert (p.get('yaw') or 0) == 0 and (p.get('scale') or 1) == 1, m['label']
    return np.array(p.get('position', [0, 0, 0]), np.float64)
GOAT = np.array([10100.0, -36.0, 6790.0])

# ---- 1. the level's goat out
def drop(m, part, whole=False):
    p = m['parts'][part]; P = arr(p, 'position', '<f4', 3); I = arr(p, 'index', '<u4', 3); off = basepiece(m)
    c = P[I].mean(1) + off
    box = (c[:, 0] > 9400) & (c[:, 0] < 10750) & (c[:, 2] > 6450) & (c[:, 2] < 7120) & (c[:, 1] > -20)  # (its legs' straw fringes down to the ground too)
    if whole: box[:] = True
    put(p, 'index', I[~box].astype('<u4'))
    return int(box.sum())
n = drop(VIL, 14) + drop(DEC, 1) + drop(DEC, 7) + drop(DEC, 23, True)
print('goat triangles out', n)

# ---- 2. markers
tmpl = None
for e in L['episodes']:
    for a in e.get('added') or []:
        if a.get('name') == 'Hockey center': tmpl = a
def coin(name, pos, yaw=0):
    b = copy.deepcopy(tmpl); b['uid'] = uid(); b['name'] = name
    b['transform'] = {'position': [float(x) for x in pos], 'rotation': [0, yaw, 0], 'scale': [1, 1, 1]}; return b
lists = [L['added']] + [e['added'] for e in L['episodes'] if e.get('added') is not None]
for lst in lists:
    lst[:] = [a for a in lst if a.get('name') not in ('Yule goat', 'Krampus', 'Krampus perch')]
    lst.append(coin('Yule goat', GOAT + [0, -100, 0], -90))   # (facing -x, as the level's did)
ep8 = L['episodes'][7]
ep8['added'].append(coin('Krampus', [10950, -136, 7300]))
ep8['added'].append(coin('Krampus perch', [8100, -112, 7700]))
for a in ep8['added']:
    if a.get('name') == 'Krampus Shine': a['transform']['position'] = [10100, 30000, 6790]

# ---- 3. hidden solid things: a third place for the hidden model (episodes 1-7: the goat's box, at +200000)
hp = HID['parts'][0]
HP = [arr(hp, 'position', '<f4', 3)]; HI = [arr(hp, 'index', '<u4', 3)]; HU = [arr(hp, 'uv', '<f4', 2)]; HC = [arr(hp, 'color', 'u1', 4)]; HN = [arr(hp, 'normal', '<f4', 3)]
count = [len(HP[0])]
def addTris(tris):  # tris: (n,3,3) world (the hidden model's own frame), each its own corners
    if not len(tris): return
    t = np.asarray(tris, np.float32).reshape(-1, 3)
    nrm = np.cross(tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0]); nrm /= np.maximum(np.linalg.norm(nrm, axis=1, keepdims=True), 1e-9)
    HP.append(t); HN.append(np.repeat(nrm, 3, 0).astype(np.float32)); HU.append(np.zeros((len(t), 2), np.float32)); HC.append(np.full((len(t), 4), 255, np.uint8))
    HI.append((np.arange(len(t), dtype=np.uint32) + count[0]).reshape(-1, 3)); count[0] += len(t)
def box(lo, hi):
    x0, y0, z0 = lo; x1, y1, z1 = hi
    v = [(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
    q = [(0,3,2,1),(4,5,6,7),(0,1,5,4),(3,7,6,2),(0,4,7,3),(1,2,6,5)]  # faces out
    t = []
    for a, b, c, d in q: t += [(v[a], v[b], v[c]), (v[a], v[c], v[d])]
    return np.array(t, np.float64)
# (no hidden box for the goat: the ground has no room for another place of the hidden model)
# the cabins' walls: their outer wall faces (the outermost each way, about each cabin's middle) made into hidden walls
# 60 out (facing out) and 60 in (facing in), in every episode (the hidden model's places at 0 and +100000)
homes = np.array([a['transform']['position'] for a in L['added'] if (a.get('name') or '').startswith('Home elf')], np.float64)
off = basepiece(CAS); slabs = []; rects = []
T = np.concatenate([(arr(p, 'position', '<f4', 3).astype(np.float64) + off)[arr(p, 'index', '<u4', 3)] for p in CAS['parts']])
nn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); ln = np.linalg.norm(nn, axis=1); ok = ln > 1e-6; nn[ok] /= ln[ok, None]; c = T.mean(1)
area = ln / 2
if True:
    for h in homes:
        sel = ok & (np.abs(nn[:, 1]) < 0.3) & (np.abs(c[:, 0] - h[0]) < 750) & (np.abs(c[:, 2] - h[2]) < 750) & (c[:, 1] > h[1] - 60) & (c[:, 1] < h[1] + 800)
        if not sel.any(): continue
        d = c - h; d[:, 1] = 0; s = np.einsum('ij,ij->i', nn, d)
        out_ = sel & (s > 0)
        # each way out, the wall: of the planes facing that way in the outer half, the one with the most face (a chimney or
        # a porch sticking out is not it), and the faces within 25 of it
        keep = np.zeros(len(T), bool)
        for i in np.nonzero(out_)[0]:
            same = np.nonzero(out_ & (np.einsum('ij,j->i', nn, nn[i]) > 0.97))[0]
            outer = same[s[same] > 0.5 * s[same].max()]
            planes = {}
            for j in outer: planes[round(s[j] / 25)] = planes.get(round(s[j] / 25), 0) + area[j]
            best = max(planes, key=planes.get) * 25
            keep[i] = abs(s[i] - best) <= 25
        # each wall (a way out): its outer faces laid flat on the wall (along it, up), filled in 20 squares, made into as few
        # rectangles as can be (its door left open), each a hidden wall 60 out facing out and 60 in facing in
        dirs = []
        for i in np.nonzero(keep)[0]:
            if not any(np.dot(nn[i], q) > 0.97 for q in dirs): dirs.append(nn[i])
        for q in dirs:
            q = q.copy(); q[1] = 0; q /= np.linalg.norm(q); u = np.array([-q[2], 0, q[0]])
            ids = [i for i in np.nonzero(keep)[0] if np.dot(nn[i], q) > 0.97]
            plane = max(np.dot(T[i].mean(0), q) for i in ids)
            UV_ = [np.stack([T[i] @ u, T[i][:, 1]], 1) for i in ids]
            lo = np.min([x.min(0) for x in UV_], 0); hi = np.max([x.max(0) for x in UV_], 0)
            nu, nv = int(np.ceil((hi[0] - lo[0]) / 20)), int(np.ceil((hi[1] - lo[1]) / 20))
            if nu <= 0 or nv <= 0: continue
            grid_ = np.zeros((nv, nu), bool)
            cu = lo[0] + (np.arange(nu) + 0.5) * 20; cv = lo[1] + (np.arange(nv) + 0.5) * 20
            Uc, Vc = np.meshgrid(cu, cv)
            for t2 in UV_:
                a_, b_, c_ = t2
                d_ = (b_[1] - c_[1]) * (a_[0] - c_[0]) + (c_[0] - b_[0]) * (a_[1] - c_[1])
                if abs(d_) < 1e-6: continue
                w0 = ((b_[1] - c_[1]) * (Uc - c_[0]) + (c_[0] - b_[0]) * (Vc - c_[1])) / d_
                w1 = ((c_[1] - a_[1]) * (Uc - c_[0]) + (a_[0] - c_[0]) * (Vc - c_[1])) / d_
                grid_ |= (w0 >= -0.02) & (w1 >= -0.02) & (1 - w0 - w1 >= -0.02)
            # the wall whole (its rectangle), less its doorway: columns with little cover in its lowest 200 (a door), open from
            # the ground to the first row covered again over them
            low = grid_[: max(1, int(200 / 20))]
            doorCols = low.mean(0) < 0.3
            def rect(c0, c1, r0, r1):
                u0, u1 = lo[0] + c0 * 20, lo[0] + c1 * 20; v0, v1 = lo[1] + r0 * 20, lo[1] + r1 * 20
                if (u1 - u0) >= 20 and (v1 - v0) >= 20: rects.append((q, u, plane, u0, u1, v0, v1))
            # (only a door at least 80 wide counts; narrow gaps are filled)
            runs = []; c0 = 0
            while c0 < nu:
                if doorCols[c0]:
                    c1 = c0
                    while c1 + 1 < nu and doorCols[c1 + 1]: c1 += 1
                    if (c1 - c0 + 1) * 20 >= 80 and c0 > 0 and c1 < nu - 1: runs.append((c0, c1 + 1))
                    c0 = c1 + 1
                else: c0 += 1
            # up to the eaves only (above them the gable narrows: the hidden walls' corners stuck out of the roof)
            notDoor = ~doorCols
            full = [grid_[r][notDoor].mean() if notDoor.any() else 0 for r in range(nv)]
            eave = nv
            for r in range(int(200 / 20), nv):
                if full[r] < 0.85: eave = r; break
            nv = eave
            at_ = 0
            for d0, d1 in runs:
                rect(at_, d0, 0, nv)
                top = nv
                for r in range(nv):
                    if r >= 5 and grid_[r, d0:d1].mean() > 0.7: top = r; break
                rect(d0, d1, top, nv)
                at_ = d1
            rect(at_, nu, 0, nv)
            # (the rows above the eaves narrow to the gable: left to the hidden walls' full width, Mario does not reach them)
def quads(rects, shift):
    global HP, HI
    for q, u, plane, u0, u1, v0, v1 in rects:
        for side in (1, -1):  # 60 out facing out, 60 in facing in
            base_ = q * (plane + side * 60) + shift
            P4 = np.array([base_ + u * u0 + [0, v0, 0], base_ + u * u1 + [0, v0, 0], base_ + u * u1 + [0, v1, 0], base_ + u * u0 + [0, v1, 0]])
            f = np.cross(P4[1] - P4[0], P4[2] - P4[0])
            tri = [[0, 1, 2], [0, 2, 3]] if np.dot(f, q * side) > 0 else [[0, 2, 1], [0, 3, 2]]
            HP.append(P4.astype(np.float32)); HN.append(np.repeat([q * side], 4, 0).astype(np.float32)); HU.append(np.zeros((4, 2), np.float32)); HC.append(np.full((4, 4), 255, np.uint8))
            HI.append((np.array(tri, np.uint32) + count[0])); count[0] += 4
print('cabin hidden walls', len(rects), 'rectangles each side')
quads(rects, np.zeros(3)); quads(rects, np.array([100000.0, 0, 0]))
put(hp, 'position', np.concatenate(HP).astype('<f4')); put(hp, 'normal', np.concatenate(HN).astype('<f4'))
put(hp, 'uv', np.concatenate(HU).astype('<f4')); put(hp, 'color', np.concatenate(HC).astype('u1')); put(hp, 'index', np.concatenate(HI).astype('<u4'))

# ---- 4. snow on tops: up-facing faces (ny > 0.55) of the village's things in every episode, outdoors (nothing over them),
# copied 4 up in the decorations' snow (its part 8): not solid
cands = []  # (model, part, P world, I selected)
SKIP = ('Christmas Mountain ground', 'Snow piles', 'Christmas Mountain snow drift', 'Lake water', 'Hidden ground', 'Ice (hotels',
        'Toboggan run', 'Not in the race', 'Castle market food', 'Climbable', 'Christmas awnings')
import io
from PIL import Image
allT = []
for m in L['models']:
    pcs = [p for p in L['pieces'] if p.get('ref') == m['id'] and not p.get('hidden') and not isinstance(p.get('group'), int)]
    for pc in pcs:
        o = np.array(pc.get('position', [0, 0, 0]), np.float64); yw = math.radians(pc.get('yaw') or 0); sc = pc.get('scale') or 1
        if abs(o[0]) > 50000: continue
        for p in m['parts']:
            P0 = arr(p, 'position', '<f4', 3).astype(np.float64); cy, sy = math.cos(yw), math.sin(yw)
            P = np.stack([(P0[:, 0]*cy + P0[:, 2]*sy)*sc, P0[:, 1]*sc, (-P0[:, 0]*sy + P0[:, 2]*cy)*sc], 1) + o
            allT.append(P[arr(p, 'index', '<u4', 3)])
    if any(m['label'].startswith(x) for x in SKIP): continue
    base = [p for p in pcs if p.get('episodes') is None]
    if len(base) != 1: continue
    o = np.array(base[0].get('position', [0, 0, 0]), np.float64)
    for pi, p in enumerate(m['parts']):
        mean = np.asarray(Image.open(io.BytesIO(base64.b64decode(p['png']))).convert('RGB'), np.float32).reshape(-1, 3).mean(0)
        if mean.min() > 190: continue  # (snow already)
        P = arr(p, 'position', '<f4', 3).astype(np.float64) + o; I = arr(p, 'index', '<u4', 3)
        T = P[I]; nn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); ln = np.linalg.norm(nn, axis=1); ok = ln > 1e-6; nn[ok] /= ln[ok, None]
        tree = m['label'] == 'Christmas Mountain decorations' and pi == 15  # (the plain green trees: snow-flecked like the others)
        up = ok & (nn[:, 1] > (0.3 if tree else 0.55))
        if up.any(): cands.append((m['label'], pi, P, I[up], nn[up]))
allT = np.concatenate(allT)
# what is over a point: in 256 cells, each triangle in the cells its box touches
amn = allT.min(1); amx = allT.max(1); cell = 256.0
grid = {}
for i in range(len(allT)):
    for gx in range(int(amn[i, 0] // cell), int(amx[i, 0] // cell) + 1):
        for gz in range(int(amn[i, 2] // cell), int(amx[i, 2] // cell) + 1):
            grid.setdefault((gx, gz), []).append(i)
grid = {k: np.array(v) for k, v in grid.items()}
def covered(pt):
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
    return bool((ins & (y > pt[1] + 25)).any())
doff = basepiece(DEC)
class Into:  # a part of the decorations' model, faces added to it
    def __init__(self, p):
        self.p = p; self.P = [arr(p, 'position', '<f4', 3)]; self.N = [arr(p, 'normal', '<f4', 3)]; self.U = [arr(p, 'uv', '<f4', 2)]
        self.C = [arr(p, 'color', 'u1', 4)]; self.I = [arr(p, 'index', '<u4', 3)]; self.n = len(self.P[0])
    def done(self):
        p = self.p
        put(p, 'position', np.concatenate(self.P).astype('<f4')); put(p, 'normal', np.concatenate(self.N).astype('<f4'))
        put(p, 'uv', np.concatenate(self.U).astype('<f4')); put(p, 'color', np.concatenate(self.C).astype('u1')); put(p, 'index', np.concatenate(self.I).astype('<u4'))
SNOW, FLECK = Into(DEC['parts'][8]), Into(DEC['parts'][24])  # white snow; the snowy trees' green flecked with snow
caps = 0
for label, pi, P, I, nn in cands:
    keepT = [t for t in I if not covered(P[t].mean(0))]
    if not keepT: continue
    tree = label == 'Christmas Mountain decorations' and pi == 15
    to = FLECK if tree else SNOW
    keepT = np.array(keepT); used = np.unique(keepT); remap = {int(v): i for i, v in enumerate(used)}
    VN = np.zeros((len(used), 3))
    for t in keepT:
        a, b, c = P[t]; f = np.cross(b - a, c - a); f /= max(np.linalg.norm(f), 1e-9)
        for v_ in t: VN[remap[int(v_)]] += f
    VN /= np.maximum(np.linalg.norm(VN, axis=1, keepdims=True), 1e-9)
    if tree:  # a skin 3 out over the tree, the flecked green, as lit as the snowy trees are
        V = P[used] + VN * 3 - doff
        shade = 0.8 + 0.2 * np.clip(VN[:, 1], 0, 1)
        col = np.stack([150 * shade, 156 * shade, 170 * shade, np.full(len(used), 255)], 1).clip(0, 255).astype(np.uint8)
        uv = np.stack([V[:, 0] / 260, (V[:, 1] + V[:, 2]) / 260], 1)
    else:     # a layer of snow 4 up
        V = P[used] + [0, 4, 0] - doff
        shade = 0.78 + 0.22 * np.clip(VN[:, 1], 0, 1)
        col = np.stack([238 * shade, 242 * shade, 250 * shade, np.full(len(used), 255)], 1).clip(0, 255).astype(np.uint8)
        uv = np.stack([V[:, 0] / 100, V[:, 2] / 100], 1)
    to.P.append(V.astype('<f4')); to.N.append(VN.astype('<f4')); to.U.append(uv.astype('<f4')); to.C.append(col)
    to.I.append(np.array([[remap[int(v_)] + to.n for v_ in t] for t in keepT], np.uint32)); to.n += len(used); caps += len(keepT)
    print('snow on', label[:30], pi, len(keepT), '(flecked)' if tree else '')
SNOW.done(); FLECK.done()
dn = SNOW.n + FLECK.n
print('snow tops', caps, 'corners', dn - len(DP[0]) if False else dn)
for m in (HID, DEC):
    m['triangles'] = int(sum(len(base64.b64decode(p['index'])) // 12 for p in m['parts']))
for m in (VIL,):
    m['triangles'] = int(sum(len(base64.b64decode(p['index'])) // 12 for p in m['parts']))
for r in L['requires']:
    if r['id'] == 'christmas-additions': r['version'] = '1.14.1'
json.dump(L, open(out, 'w'))
