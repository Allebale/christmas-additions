# Level 158 from 157 (Allebale, Dec 17):
#  - the cabins' hidden walls made again for every wall of each cabin (157's, from 154, missed the walls more than 750 from
#    each cabin's Home elf, who stand off the middle)
#  - snow on Santa statue's pedestal round his feet (its top is two big faces, under him in their middles: cut to a grid first)
import json, base64, copy, math, numpy as np, sys
src, out = sys.argv[1], sys.argv[2]
L = json.load(open(src))
def arr(p, k, dt, w): return np.frombuffer(base64.b64decode(p[k]), dt).reshape(-1, w).copy()
def put(p, k, a): p[k] = base64.b64encode(np.ascontiguousarray(a).tobytes()).decode()
CAS = [m for m in L['models'] if m['label'].startswith("Santa's castle")][0]
HID = [m for m in L['models'] if m['label'].startswith('Hidden ground')][0]
SP = [m for m in L['models'] if m['label'].startswith('Snow piles')][0]
DEC = [m for m in L['models'] if m['label'] == 'Christmas Mountain decorations'][0]
def basepiece(m):
    ps = [p for p in L['pieces'] if p.get('ref') == m['id'] and p.get('episodes') is None and not isinstance(p.get('group'), int)]
    assert len(ps) == 1, m['label']; return np.array(ps[0].get('position', [0, 0, 0]), np.float64)
# ---- 1. 157's cabin walls out of the hidden model's part 0 (every one of its faces inside a cabin, as 153 had none there)
hp = HID['parts'][0]
HP0 = arr(hp, 'position', '<f4', 3).astype(np.float64); HI0 = arr(hp, 'index', '<u4', 3)
cc = HP0[HI0].mean(1); cc[:, 0] = np.where(cc[:, 0] > 50000, cc[:, 0] - 100000, cc[:, 0])
homes0 = np.array([a['transform']['position'] for a in L['added'] if (a.get('name') or '').startswith('Home elf')], np.float64)
# the cabins' walls: their outer wall faces (the outermost each way, about each cabin's middle) made into hidden walls
# 60 out (facing out) and 60 in (facing in), in every episode (the hidden model's places at 0 and +100000)
homes = homes0
off = basepiece(CAS); slabs = []; rects = []
T = np.concatenate([(arr(p, 'position', '<f4', 3).astype(np.float64) + off)[arr(p, 'index', '<u4', 3)] for p in CAS['parts']])
nn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); ln = np.linalg.norm(nn, axis=1); ok = ln > 1e-6; nn[ok] /= ln[ok, None]; c = T.mean(1)
area = ln / 2
# (each cabin by its walls' box, the walls' piece of 28 corners in the castle model's part 0, not by 750 round its Home elf:
# the elves stand off the middle, and a wall further than 750 had none; Allebale, Dec 17)
cp0 = CAS['parts'][0]; P0 = arr(cp0, 'position', '<f4', 3).astype(np.float64) + off; I0 = arr(cp0, 'index', '<u4', 3)
key = np.round(P0 / 2).astype(np.int64); _, inv = np.unique(key, axis=0, return_inverse=True); inv = inv.ravel()
par = list(range(inv.max() + 1))
def f_(x):
    while par[x] != x: par[x] = par[par[x]]; x = par[x]
    return x
for a_, b_, c_ in inv[I0]:
    r = f_(a_); par[f_(b_)] = r; par[f_(c_)] = r
roots = {}
for t, (a_, b_, c_) in enumerate(inv[I0]): roots.setdefault(f_(a_), []).append(t)
boxes = []
for r, ts in roots.items():
    if len(ts) != 28: continue
    vs = np.unique(I0[ts])
    Q = P0[vs]; lo_, hi_ = Q.min(0), Q.max(0)
    if hi_[1] - lo_[1] < 900: continue
    hm = [h for h in homes if lo_[0] < h[0] < hi_[0] and lo_[2] < h[2] < hi_[2]]
    if not hm: continue
    boxes.append((lo_, hi_, hm[0], np.array(ts)))
print('cabins', len(boxes))
if True:
    for lo_, hi_, hm, wts in boxes:
        h = np.array([(lo_[0] + hi_[0]) / 2, hm[1], (lo_[2] + hi_[2]) / 2])
        mine = np.zeros(len(T), bool); mine[wts] = True  # (T starts with part 0's faces)
        sel = mine & ok & (np.abs(nn[:, 1]) < 0.3) & (c[:, 0] > lo_[0] - 25) & (c[:, 0] < hi_[0] + 25) & (c[:, 2] > lo_[2] - 25) & (c[:, 2] < hi_[2] + 25) & (c[:, 1] > h[1] - 60) & (c[:, 1] < h[1] + 800)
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
                # (past the wall's ends by 90, so the walls round a cabin meet at its corners: they stopped at the wall's
                # end, 60 out, leaving a gap at each corner, and Mario slipped through it to the thin wall)
                if c0 == 0: u0 -= 90
                if c1 == nu: u1 += 90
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

inside = np.zeros(len(HI0), bool)
for lo_, hi_, hm, _w in boxes:
    inside |= (cc[:, 0] > lo_[0] - 100) & (cc[:, 0] < hi_[0] + 100) & (cc[:, 2] > lo_[2] - 100) & (cc[:, 2] < hi_[2] + 100)
print('old cabin wall faces out', int(inside.sum()))
HI0 = HI0[~inside]
HP = [arr(hp, 'position', '<f4', 3)]; HI = [HI0]; HU = [arr(hp, 'uv', '<f4', 2)]; HC = [arr(hp, 'color', 'u1', 4)]; HN = [arr(hp, 'normal', '<f4', 3)]
count = [len(HP[0])]
def quads(rects, shift):
    for q, u, plane, u0, u1, v0, v1 in rects:
        for side in (1, -1):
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
HID['triangles'] = int(sum(len(base64.b64decode(p['index'])) // 12 for p in HID['parts']))

# ---- 2. snow on Santa statue's pedestal: its top (Snow piles part 12, two faces up at y 307 round -2600,12600) cut to 20s,
# each square not under him capped
doff = basepiece(DEC)
def world(m, pi):
    p = m['parts'][pi]; return arr(p, 'position', '<f4', 3).astype(np.float64) + basepiece(m), arr(p, 'index', '<u4', 3), p
allT = []
for m in L['models']:
    for pc in [p for p in L['pieces'] if p.get('ref') == m['id'] and not p.get('hidden') and not isinstance(p.get('group'), int)]:
        o = np.array(pc.get('position', [0, 0, 0]), np.float64)
        if abs(o[0]) > 50000: continue
        for p in m['parts']:
            P = arr(p, 'position', '<f4', 3).astype(np.float64) + o; allT.append(P[arr(p, 'index', '<u4', 3)])
allT = np.concatenate(allT); amn = allT.min(1); amx = allT.max(1); cell = 256.0; grid = {}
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
class Into:
    def __init__(self, p):
        self.p = p; self.P = [arr(p, 'position', '<f4', 3)]; self.N = [arr(p, 'normal', '<f4', 3)]; self.U = [arr(p, 'uv', '<f4', 2)]
        self.C = [arr(p, 'color', 'u1', 4)]; self.I = [arr(p, 'index', '<u4', 3)]; self.n = len(self.P[0])
    def done(self):
        p = self.p
        put(p, 'position', np.concatenate(self.P).astype('<f4')); put(p, 'normal', np.concatenate(self.N).astype('<f4'))
        put(p, 'uv', np.concatenate(self.U).astype('<f4')); put(p, 'color', np.concatenate(self.C).astype('u1')); put(p, 'index', np.concatenate(self.I).astype('<u4'))
SNOW, FLECK = Into(DEC['parts'][8]), Into(DEC['parts'][24])
def cap(P, I, tree, what):
    keepT = [t for t in I if tree or not covered(P[t].mean(0))]  # (a tree's skin all over its tiers, as the snowy trees are)
    if not keepT: return 0
    to = FLECK if tree else SNOW
    keepT = np.array(keepT); used = np.unique(keepT); remap = {int(v): i for i, v in enumerate(used)}
    VN = np.zeros((len(used), 3))
    for t in keepT:
        a, b, c = P[t]; f = np.cross(b - a, c - a); f /= max(np.linalg.norm(f), 1e-9)
        for v_ in t: VN[remap[int(v_)]] += f
    VN /= np.maximum(np.linalg.norm(VN, axis=1, keepdims=True), 1e-9)
    if tree:
        V = P[used] + VN * 3 - doff; shade = 0.8 + 0.2 * np.clip(VN[:, 1], 0, 1)
        col = np.stack([150 * shade, 156 * shade, 170 * shade, np.full(len(used), 255)], 1).clip(0, 255).astype(np.uint8)
        uv = np.stack([V[:, 0] / 260, (V[:, 1] + V[:, 2]) / 260], 1)
    else:
        V = P[used] + [0, 4, 0] - doff; shade = 0.78 + 0.22 * np.clip(VN[:, 1], 0, 1)
        col = np.stack([238 * shade, 242 * shade, 250 * shade, np.full(len(used), 255)], 1).clip(0, 255).astype(np.uint8)
        uv = np.stack([V[:, 0] / 100, V[:, 2] / 100], 1)
    to.P.append(V.astype('<f4')); to.N.append(VN.astype('<f4')); to.U.append(uv.astype('<f4')); to.C.append(col)
    to.I.append(np.array([[remap[int(v_)] + to.n for v_ in t] for t in keepT], np.uint32)); to.n += len(used)
    print('snow on', what, len(keepT), '(flecked)' if tree else ''); return len(keepT)

P, I, _ = world(SP, 12)
TT = P[I]; fn = np.cross(TT[:, 1] - TT[:, 0], TT[:, 2] - TT[:, 0]); fn /= np.maximum(np.linalg.norm(fn, axis=1, keepdims=True), 1e-9)
cen = TT.mean(1)
top = (fn[:, 1] > 0.9) & (np.abs(cen[:, 0] + 2600) < 500) & (np.abs(cen[:, 2] - 12600) < 500)
print('pedestal top faces', int(top.sum()))
G = 40; SPp, SIp = [], []
for t in I[top]:
    a_, b_, c_ = P[t]; idx = {}
    for i in range(G + 1):
        for j in range(G + 1 - i):
            idx[i, j] = len(SPp); SPp.append(a_ + (b_ - a_) * i / G + (c_ - a_) * j / G)
    for i in range(G):
        for j in range(G - i):
            SIp.append([idx[i, j], idx[i + 1, j], idx[i, j + 1]])
            if j < G - i - 1: SIp.append([idx[i + 1, j], idx[i + 1, j + 1], idx[i, j + 1]])
SPp = np.array(SPp); SIp = np.array(SIp)
n = cap(SPp, SIp, False, 'pedestal')
SNOW.done(); FLECK.done()
DEC['triangles'] = int(sum(len(base64.b64decode(p['index'])) // 12 for p in DEC['parts']))
for r in L['requires']:
    if r['id'] == 'christmas-additions': r['version'] = '1.14.5'
json.dump(L, open(out, 'w'))
