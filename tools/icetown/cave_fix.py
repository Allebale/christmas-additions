# The Ice Cave itself: gaps closed (round the shaft in the ceiling, the ledges' ends, under the lake), the slide one smooth
# trough, ice floes with thickness, water with a picture of its own, shadows only where something is under them
import numpy as np, math, collections, base64, io
import shapely.geometry as sg, shapely.ops as so
import holes, kit
from holes import arr, append, drop
from kit import Mesh, Kit, WHITE
def model(S, start): return next(m for m in S['models'] if m['label'].startswith(start))
def piece(S, m): return next(p for p in S['pieces'] if p['kind'] == 'model' and p['ref'] == m['id'])
def tris(p): return arr(p, 'position', '<f4', 3)[arr(p, 'index', '<u4', 3)].astype(float)
def lists(S):  # the level's things: its own list, and each episode's of its own (the Ice Cave's episode plays with its own)
    return [S['added']] + [e['added'] for e in S['episodes'] if 'added' in e]
def boundary(p, step=1.):
    # the open edges' closed lines, as corner numbers in the order that closes them
    P = arr(p, 'position', '<f4', 3); I = arr(p, 'index', '<u4', 3); key = {}; rep = []; K = []
    for i, q in enumerate(np.round(P / step).astype(int)):
        t = tuple(q)
        if t not in key: key[t] = len(rep); rep.append(i)
        K.append(key[t])
    E = collections.Counter((K[t[e]], K[t[(e + 1) % 3]]) for t in I for e in range(3)); nx = collections.defaultdict(list); [nx[a].append(b) for (a, b), n in E.items() if a != b and n > E.get((b, a), 0)]; out = []
    while any(nx.values()):
        a = next(k for k, v in nx.items() if v); path = [a]; b = nx[a].pop()
        while b != a and nx[b]: path.append(b); b = nx[b].pop()
        if b == a: out.append([rep[q] for q in path[::-1]])
    return out
def flat(p, T, C, uv, k=None):
    # loose triangles with their own flat normals
    T = np.asarray(T, float); n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); n /= np.maximum(np.linalg.norm(n, axis=1), 1e-9)[:, None]; append(p, T.reshape(-1, 3), np.repeat(n, 3, 0), uv(T.reshape(-1, 3), np.repeat(n, 3, 0)), np.broadcast_to(C, (len(T) * 3, 4)), np.arange(len(T) * 3).reshape(-1, 3))
def cavern(S):
    m = model(S, 'Ice Cave: the cavern'); p = m['parts'][0]; P = arr(p, 'position', '<f4', 3); L = boundary(p); r = np.random.default_rng(5); done = []
    q = tris(p); I = arr(p, 'index', '<u4', 3); U = arr(p, 'uv', '<f4', 2)[I]; e = np.linalg.norm(q[:, 1] - q[:, 0], axis=1) / np.maximum(np.linalg.norm(U[:, 1] - U[:, 0], axis=1), 1e-9); k = float(np.median(e)); col = np.median(arr(p, 'color', 'u1', 4), 0)
    box = lambda X, N: np.where(abs(N[:, 1:2]) > .7, X[:, [0, 2]], np.stack([X[:, 0] * abs(N[:, 2]) + X[:, 2] * abs(N[:, 0]), X[:, 1]], 1)) / k
    for l in L:
        X = P[l].astype(float); y0, y1 = X[:, 1].min(), X[:, 1].max(); n = len(X)
        if n > 60 and y1 < -4000:  # the walls' foot under the lake: down to the floor
            Y = np.roll(X, -1, 0); d = lambda a: np.stack([a[:, 0], np.full(len(a), -6520.), a[:, 2]], 1); T = np.concatenate([np.stack([X, Y, d(Y)], 1), np.stack([X, d(Y), d(X)], 1)]); flat(p, T, col * (.8, .8, .85, 1), box); done.append('foot')
        if n == 16 and y1 < 5000: ring = X
        if 5 <= n <= 8 and y0 > 6000: hole = X
    c = ring.mean(0); ang = lambda X: np.unwrap(np.arctan2(X[:, 2] - c[2], X[:, 0] - c[0]))
    def by_angle(X): a = np.arctan2(X[:, 2] - c[2], X[:, 0] - c[0]); o = np.argsort(a); return X[o], a[o]
    R0, a0 = by_angle(ring); H, ah = by_angle(hole); hp = lambda a: np.array([np.interp(a, np.concatenate([[ah[-1] - 2 * np.pi], ah, [ah[0] + 2 * np.pi]]), np.concatenate([[H[-1, i]], H[:, i], [H[0, i]]])) for i in range(3)])
    rows = [R0] + [np.array([(R0[i] - c) * (s, 0, s) * r.uniform(.95, 1.06) * (1 - w) + c * (1, 0, 1) * (1 - w) + hp(a0[i]) * w + (0, (R0[i, 1] + (hp(a0[i])[1] - R0[i, 1]) * w) - hp(a0[i])[1] * w + r.uniform(-60, 60), 0) for i in range(16)]) for s, w in ((1.10, .10), (1.22, .30), (1.4, .58), (1.6, .82))]
    T = []
    def quad(a, b, cc, d): T.extend([(a, b, cc), (a, cc, d)])
    for A, B in zip(rows, rows[1:]):
        for i in range(16): j = (i + 1) % 16; quad(A[i], A[j], B[j], B[i])
    A = rows[-1]; ids = sorted([(a0[i], 0, i) for i in range(16)] + [(ah[i], 1, i) for i in range(len(H))]); ci, cj = 15, len(H) - 1  # last ring to the hole's corners, going round
    for a, w, i in ids:
        if w == 0: T.append((A[ci], A[i], H[cj])); ci = i
        else: T.append((A[ci], H[i], H[cj])); cj = i
    T = np.array(T); n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); out = T.mean(1) - c; out[:, 1] = -(abs(out[:, [0, 2]]).sum(1)) * .2; s = np.sign((n * out).sum(1)); T[s < 0] = T[s < 0][:, ::-1]; flat(p, T, col * (.9, .92, .95, 1), box); done.append('shaft'); holes.tidy(m); assert sorted(done) == ['foot', 'shaft'], done
def swap(m, mesh, id_, label, sep):
    n = mesh.model(id_, label, sep); m.clear(); m.update(n)
    if not sep: m.pop('separate', None)
def slide(S):
    m = model(S, 'Ice Cave: the ice slide'); T = tris(m['parts'][0]); mids = []
    for s in range(36): f = T[s * 6:s * 6 + 2]; mids += [(f[0][0] + f[1][2]) / 2, (f[0][1] + f[0][2]) / 2]
    M = [mids[0]]
    for q in mids[1:]:
        if np.linalg.norm(q - M[-1]) > 90: M.append(q)
    M[-1] = mids[-1]; M = np.array(M); d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(M, axis=0), axis=1))]); n = 84; t = np.linspace(0, d[-1], n); C = np.stack([np.interp(t, d, M[:, i]) for i in range(3)], 1)
    for _ in range(3): C[1:-1] = C[1:-1] * .5 + (C[2:] + C[:-2]) * .25
    F = np.gradient(C, axis=0); F[:, 1] = 0; F /= np.linalg.norm(F, axis=1)[:, None]; R = np.stack([-F[:, 2], F[:, 1] * 0, F[:, 0]], 1); L = Mesh(); k = Kit(L, L)
    prof = [(-380, 0), (0, -8), (380, 0), (428, 50), (456, 140), (462, 250), (486, 282), (522, 280), (546, 246), (536, 120), (470, -40), (250, -110), (-250, -110), (-470, -40), (-536, 120), (-546, 246), (-522, 280), (-486, 282), (-462, 250), (-456, 140), (-428, 50)]
    N = len(prof); X = np.array([[C[i] + R[i] * u + (0, v, 0) for u, v in prof] for i in range(n)]); w = np.concatenate([[0], np.cumsum([math.dist(prof[i], prof[(i + 1) % N]) for i in range(N)])])
    for j in range(N):
        a, b = prof[j], prof[(j + 1) % N]; top = min(a[1], b[1]) >= 240; under = max(a[1], b[1]) < 0 and max(abs(a[0]), abs(b[0])) >= 250; tex = 'snow' if top else 'ice'; c0 = (1, 1, 1) if top else (.42, .60, .80) if under else (.68, .88, 1.0) if abs(a[0]) + abs(b[0]) < 800 else (.76, .92, 1.0); K = kit.PX[tex]
        for i in range(n - 1):
            q = [X[i, j], X[i, (j + 1) % N], X[i + 1, (j + 1) % N], X[i + 1, j]]; m_ = np.mean(q, 0); nn = np.cross(q[1] - q[0], q[2] - q[0]); u = [(w[j] / K, t[i] / K), (w[j + 1] / K, t[i] / K), (w[j + 1] / K, t[i + 1] / K), (w[j] / K, t[i + 1] / K)]
            if j == [prof.index((0, -8)), 0][0] and nn[1] < 0: raise SystemExit('slide: inside out')
            k.raw(L, tex, q, u, c0)
    for e in (0, n - 1):
        P2 = np.array(prof, float); I = np.array(kit.earcut.triangulate_float64(P2, np.array([N]))).reshape(-1, 3); e1, e2 = P2[I[:, 1]] - P2[I[:, 0]], P2[I[:, 2]] - P2[I[:, 0]]; ar = e1[:, 0] * e2[:, 1] - e1[:, 1] * e2[:, 0]; nrm = -F[e] if e == 0 else F[e]
        V = X[e]; g = np.cross(V[I[0, 1]] - V[I[0, 0]], V[I[0, 2]] - V[I[0, 0]]) @ nrm; I = I if g > 0 else I[:, ::-1]; k.raw(L, 'ice', V, P2 / 900, (.6, .8, .98), I, N=nrm)
    swap(m, L, m['id'], m['label'], False); return C
def floes(S):
    # the flat plates on the lower lake: ice floes with sides under the water, snow on them; where two lay across each other, one
    a, b = model(S, 'Ice Cave: crystal beams'), model(S, 'Ice Cave: icicles'); pa, pb = a['parts'][0], b['parts'][0]; Ps = []; T = tris(pa); wet = lambda T: (T[..., 1].min(1) > -4045) & (T[..., 1].max(1) < -3940); f = wet(T); I = arr(pa, 'index', '<u4', 3); col = arr(pa, 'color', 'u1', 4)[I[:, 0]]
    par = {}
    def fd(x):
        while par.setdefault(x, x) != x: x = par[x]
        return x
    J = np.nonzero(f)[0]; key = lambda v: tuple(np.round(v).astype(int))
    for i in J: q = [fd(key(v)) for v in T[i]]; par[q[1]] = q[0]; par[fd(key(T[i][2]))] = fd(q[0])
    G = collections.defaultdict(list); [G[fd(key(T[i][0]))].append(i) for i in J]
    for g in G.values():
        up = [i for i in g if np.cross(T[i][1] - T[i][0], T[i][2] - T[i][0])[1] > 1]; U = so.unary_union([sg.Polygon(T[i][:, [0, 2]]).buffer(.5) for i in up]); Ps.append((U.buffer(-.5).simplify(3), col[g].mean(0)[:3] / 255, max(T[i][:, 1].max() for i in up)))
    keep = ~f; drop(pa, keep); drop(pb, ~wet(tris(pb))); holes.tidy(a); holes.tidy(b); un = so.unary_union([p.buffer(6) for p, *_ in Ps]); L = Mesh(); k = Kit(L, L); r = np.random.default_rng(9); n = 0
    for P in getattr(un, 'geoms', [un]):
        P = P.buffer(-6); c0 = np.mean([c for p, c, _ in Ps if p.intersects(P)], 0); top = max(y for p, _, y in Ps if p.intersects(P)); P = sg.polygon.orient(P, -1); O = np.array(P.exterior.segmentize(420).coords)[:-1]; cen = np.array(P.centroid.coords[0]); tint = tuple(np.clip(np.array(c0) * .55 + np.array((.62, .80, .92)) * .5, 0, 1)); lo = tuple(np.array(tint) * (.45, .58, .72)); n += 1
        ring = lambda s, y: np.stack([cen[0] + (O[:, 0] - cen[0]) * s, np.full(len(O), y), cen[1] + (O[:, 1] - cen[1]) * s], 1); q = len(O); A, B, C_ = ring(1, top - 14), ring(.985, top), ring(.93, top - 105)
        def poly(R, C, tex, up=True):
            V = R[:, [0, 2]].astype(float); I = np.array(kit.earcut.triangulate_float64(V, np.array([len(V)]))).reshape(-1, 3); w = np.cross(R[I[:, 1]] - R[I[:, 0]], R[I[:, 2]] - R[I[:, 0]])[:, 1]; I[(w < 0) == up] = I[(w < 0) == up][:, ::-1]; k.raw(L, tex, R, V / kit.PX[tex], C, I, N=(0, 1 if up else -1, 0))
        poly(B, tint, 'ice'); 
        for i in range(q):
            j = (i + 1) % q
            for X, Y, c1, c2 in ((A, B, tint, tuple(np.minimum(np.array(tint) * 1.25, 1))), (C_, A, lo, tint)):
                Z = [X[i], X[j], Y[j], Y[i]]; cc = [c1, c1, c2, c2]; nn = np.cross(Z[1] - Z[0], Z[2] - Z[0])
                if nn[0] * (Z[0][0] - cen[0]) + nn[2] * (Z[0][2] - cen[1]) < 0: Z, cc = Z[::-1], cc[::-1]
                k.face(L, 'ice', Z, cc)
        for z in range(max(1, int(P.area / 1.6e6))):  # snow lying on it
            for _ in range(30):
                x0, y0, x1, y1 = P.bounds; e = np.array([r.uniform(x0, x1), r.uniform(y0, y1)]); R0 = r.uniform(170, 420); m = 11; rad = R0 * r.uniform(.72, 1.15, m); s = np.array([[e[0] + rad[i] * math.cos(i * 6.2832 / m) * 1.25, e[1] + rad[i] * math.sin(i * 6.2832 / m)] for i in range(m)])
                if P.buffer(-60).contains(sg.Polygon(s)): break
            else: continue
            lo_, hi = np.stack([s[:, 0], np.full(m, top + .5), s[:, 1]], 1), np.stack([e[0] + (s[:, 0] - e[0]) * .8, np.full(m, top + 13), e[1] + (s[:, 1] - e[1]) * .8], 1); poly(hi, (1, 1, 1), 'snow')
            for i in range(m): j = (i + 1) % m; k.face(L, 'snow', [lo_[j], lo_[i], hi[i], hi[j]], [(.82, .9, 1)] * 2 + [(1, 1, 1)] * 2)
    i = 'model-1cef10e50175'; S['models'].append(L.model(i, 'Ice Cave: ice floes on the lake', False)); S['models'][-1].pop('separate'); S['pieces'].append(dict(uid='p1cef10e5', kind='model', ref=i, label='Ice Cave: ice floes on the lake', position=[0, 0, 0], yaw=0, scale=1, solid=True, ground='ice')); return n, L.tris()
def water(S):
    m = model(S, 'Ice Cave: the lower lake'); p = m['parts'][0]; f = io.BytesIO(); kit.TX.water().save(f, 'PNG'); p['png'] = base64.b64encode(f.getvalue()).decode(); X = arr(p, 'position', '<f4', 3); a = .42; e = lambda x, t: base64.b64encode(np.ascontiguousarray(x).astype(t).tobytes()).decode(); K = 1900
    p['uv'] = e(np.stack([X[:, 0] * math.cos(a) + X[:, 2] * math.sin(a), X[:, 2] * math.cos(a) - X[:, 0] * math.sin(a)], 1) / K, '<f4'); c = arr(p, 'color', 'u1', 4).copy(); c[:, :3] = (74, 126, 196); p['color'] = e(c, 'u1')
def shadows(S, path):
    # out: the ones on old plates, on the water, on the old houses (the hard dark ones), on the old slide, and any with nothing under
    m = model(S, 'Ice Cave: shadows'); n0 = sum(len(tris(p)) for p in m['parts']); parts = m['parts']; m['parts'] = [p for i, p in enumerate(parts) if i not in (0, 1, 6)]; M = {x['id']: x for x in S['models']}
    import town
    G = town.Ground(town.tris_of(M, S['pieces'], lambda p: p['ref'] != m['id'] and 'town' not in p['label']))
    for p in m['parts']:
        T = tris(p); c = T.mean(1); n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); n /= np.maximum(np.linalg.norm(n, axis=1), 1e-9)[:, None]; keep = ~((T[..., 1].max(1) < -3940) & (T[..., 1].min(1) > -4045))
        d = np.min([np.hypot(c[:, 0] - q[0], c[:, 2] - q[2]) + 1e6 * (abs(c[:, 1] - q[1] - 90) > 330) for q in path], 0); keep &= d > 560; e = np.min([np.hypot(c[:, 0] - q[0], c[:, 2] - q[2]) + 1e6 * (abs(c[:, 1] - q[1]) > 700) for q in path], 0); keep &= e > 1500
        for i in np.nonzero(keep & (n[:, 1] > .3))[0]:
            if not any(abs(h - c[i, 1]) < 45 for h in G.ys(c[i, 0], c[i, 2])): keep[i] = False
        drop(p, keep)
    m['parts'] = [p for p in m['parts'] if len(tris(p))]; holes.tidy(m); return n0, m['triangles']
def slide_sides(S, path):
    # the old slide's walls had backs of their own among the crystals
    m = model(S, 'Ice Cave: icicles')
    for p in m['parts']:
        c = tris(p).mean(1); d = np.min([np.hypot(c[:, 0] - q[0], c[:, 2] - q[2]) + 1e6 * (abs(c[:, 1] - q[1] - 120) > 220) for q in path], 0); drop(p, d > 520)
    m['parts'] = [p for p in m['parts'] if len(tris(p))]; holes.tidy(m)
def shift(S, lo, hi, about, turn, by, scale=(1, 1, 1), parts=None):
    # the loose things wholly within a box (lo..hi) turned about a point, sized and moved
    n = 0; c, k = math.cos(math.radians(turn)), math.sin(math.radians(turn)); e = lambda a: base64.b64encode(np.ascontiguousarray(a).astype('<f4').tobytes()).decode(); about = np.array(about, float); rot = lambda X: np.stack([X[:, 0] * c + X[:, 2] * k, X[:, 1], -X[:, 0] * k + X[:, 2] * c], 1)
    for start in ('Ice Cave: icicles', 'Ice Cave: islands'):
        for p in model(S, start)['parts']:
            P = arr(p, 'position', '<f4', 3).astype(float); I = arr(p, 'index', '<u4', 3); w = ((P[I] >= np.array(lo) - 1) & (P[I] <= np.array(hi) + 1)).all((1, 2)); v = np.unique(I[w])
            if not len(v): continue
            assert not np.isin(I[~w], v).any(), 'shared corners'; N = arr(p, 'normal', '<f4', 3).astype(float); P[v] = rot((P[v] - about) * scale) + about + by; N[v] = rot(N[v]); p['position'], p['normal'] = e(P), e(N); n += int(w.sum())
    assert n, 'nothing there'
    for p in model(S, 'Ice Cave: shadows')['parts']:  # and the shade that lay on it
        T = tris(p); drop(p, ~((T >= np.array(lo) - (30, -25, 30)) & (T <= np.array(hi) + (30, 45, 30))).all((1, 2)))
    return n
def walls(S):
    # the cave's walls: finer faces, a rock picture 8 times as broad and bent, and light and dark patches, so nothing repeats as a grid
    m = model(S, 'Ice Cave: the cavern'); p = m['parts'][0]; T = tris(p); C = arr(p, 'color', 'u1', 4)[arr(p, 'index', '<u4', 3)].astype(float); NN = arr(p, 'normal', '<f4', 3)[arr(p, 'index', '<u4', 3)].astype(float)
    half = lambda A: np.concatenate([np.stack(q, 1) for q in ((A[:, 0], (A[:, 0] + A[:, 1]) / 2, (A[:, 0] + A[:, 2]) / 2), (A[:, 1], (A[:, 1] + A[:, 2]) / 2, (A[:, 1] + A[:, 0]) / 2), (A[:, 2], (A[:, 2] + A[:, 0]) / 2, (A[:, 2] + A[:, 1]) / 2), ((A[:, 0] + A[:, 1]) / 2, (A[:, 1] + A[:, 2]) / 2, (A[:, 2] + A[:, 0]) / 2))])
    T, C, NN = half(T), half(C), half(NN); X, C, NN = T.reshape(-1, 3), C.reshape(-1, 4), NN.reshape(-1, 3); r = np.random.default_rng(77); K = [(r.normal(size=(7, 3)) / w, r.uniform(0, 6.283, 7)) for w in (900, 1500, 2600, 4800)]; wave = lambda q, s=0.: np.sin(X @ K[q][0].T + K[q][1] + s).sum(1) / 7 ** .5
    n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); n /= np.maximum(np.linalg.norm(n, axis=1), 1e-9)[:, None]; W = 4300.
    # round the cave's middle for the walls, from above for floors and roofs
    mid = (T.min((0, 1)) + T.max((0, 1))) / 2; a = np.arctan2(T[..., 0] - mid[0], T[..., 2] - mid[2]); a = a[:, :1] + (a - a[:, :1] + np.pi) % (2 * np.pi) - np.pi; R = 15000.; turns = round(2 * np.pi * R / W); wall = abs(n[:, 1]) < .72
    U = np.where(wall[:, None, None], np.stack([a / (2 * np.pi) * turns, -T[..., 1] / W], -1), T[..., [0, 2]] / W).reshape(-1, 2) + np.stack([.10 * wave(2) + .05 * wave(1), .10 * wave(2, 2.1) + .05 * wave(1, 1.3)], 1)
    f = 1 + .13 * wave(3) + .10 * wave(2, .7) + .06 * wave(1, 2.) + .04 * wave(0); C[:, :3] = np.clip(C[:, :3] * f[:, None] * (1 - .05 * wave(2, 4.)[:, None] * np.array((1, 0, -1))), 0, 255)
    im = io.BytesIO(); kit.TX.rock().save(im, 'PNG'); e = lambda x, t: base64.b64encode(np.ascontiguousarray(x).astype(t).tobytes()).decode(); p.update(png=base64.b64encode(im.getvalue()).decode(), position=e(X, '<f4'), normal=e(NN, '<f4'), uv=e(U, '<f4'), color=e(C.round(), 'u1'), index=e(np.arange(len(X)).reshape(-1, 3), '<u4'))
def pieces(p):
    P, I = arr(p, 'position', '<f4', 3).astype(float), arr(p, 'index', '<u4', 3); key = {}; K = [key.setdefault(tuple(q), len(key)) for q in np.round(P / 2).astype(int)]; par = list(range(len(key)))
    def fd(x):
        while par[x] != x: par[x] = par[par[x]]; x = par[x]
        return x
    for t in I: a = fd(K[t[0]]); par[fd(K[t[1]])] = a; par[fd(K[t[2]])] = a
    G = collections.defaultdict(list); [G[fd(K[t[0]])].append(i) for i, t in enumerate(I)]; return P, I, list(G.values())
def crystals(S):
    # the two crystal bridges end in the islands' snow, level with it; the two great crystals stand clear of them; all the
    # crystals stop Mario (hidden upright walls: the game has no walls on slanting faces)
    a, b = model(S, 'Ice Cave: crystal beams'), model(S, 'Ice Cave: icicles'); pa, pb = a['parts'][0], b['parts'][0]; e = lambda x, t: base64.b64encode(np.ascontiguousarray(x).astype(t).tobytes()).decode(); shade = model(S, 'Ice Cave: shadows'); gone = []
    P, I, G = pieces(pa); br = []
    for g in G:
        v = np.unique(I[g]); X = P[v]
        if len(g) != 20 or np.ptp(X, axis=0).max() < 1000: continue
        c = X.mean(0); one = c[0] < 3000; h = np.array((.929, 0, .261) if one else (.925, 0, .322)); h /= np.linalg.norm(h); t = (X - c) @ h; lo = t < 0; t0, y0, t1, y1 = (-900, 800, 960, 1250) if one else (-1000, 1250, 160, 1600); gone.append((c, np.linalg.svd(X - c)[2][0], 430))
        for q, tt, yy in ((lo, t0, y0), (~lo, t1, y1)): o = X[q].mean(0); top = X[q][:, 1].max() - o[1]; P[v[q]] = X[q] - o + c * (1, 0, 1) + h * tt + (0, yy - 4 - top, 0)
        Y = P[v]; ax = Y[~lo].mean(0) - Y[lo].mean(0); br.append((Y.mean(0), ax / np.linalg.norm(ax)))
    assert len(br) == 2; T = P[I]; n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); n /= np.maximum(np.linalg.norm(n, axis=1), 1e-9)[:, None]; N = arr(pa, 'normal', '<f4', 3).copy()
    for g in G:
        if len(g) == 20: N[I[g].ravel()] = np.repeat(n[g], 3, 0)
    pa['position'], pa['normal'] = e(P, '<f4'), e(N, '<f4')
    P, I, G = pieces(pb); big = [g for g in G if len(g) == 20 and np.ptp(P[I[g]].reshape(-1, 3), axis=0).max() > 3000]; assert len(big) == 2; keep = np.ones(len(I), bool); solids = []
    for g in big:
        v = np.unique(I[g]); X = P[v]; c = X.mean(0); ax = np.linalg.svd(X - c)[2][0]; gone.append((c, ax, 430)); best = None
        for d in range(0, 2600, 50):  # the least step aside that leaves both bridges free, and the air over them
            for q in range(24):
                s = np.array((math.cos(q * .2618), 0, math.sin(q * .2618))) * d; ok = True
                for cb, xb in br:
                    for u in np.linspace(-1000, 1000, 21):
                        for up in (0, 330, 520): w = cb + xb * u + (0, up, 0) - c - s; ok &= np.linalg.norm(w - ax * (w @ ax)) > 394 + (330 if up == 0 else 240)
                if ok: best = s; break
            if best is not None: break
        P[v] += best; print('great crystal aside', best.round()); keep[g] = False; T = P[I[g]]; C = arr(pb, 'color', 'u1', 4)[I[g]].reshape(-1, 4); append(pa, T.reshape(-1, 3), np.repeat(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]) / np.linalg.norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]), axis=1)[:, None], 3, 0), arr(pb, 'uv', '<f4', 2)[I[g]].reshape(-1, 2), C, np.arange(len(g) * 3).reshape(-1, 3)); solids.append((T, 1e9))
    for g in G:
        X = P[I[g]].reshape(-1, 3)
        if len(g) in (25, 26, 52) and np.ptp(X[:, 1]) > 300 and g not in big and np.ptp(X, axis=0).max() < 1300 and np.ptp(X[:, 1]) > 1.0 * max(np.ptp(X[:, 0]), np.ptp(X[:, 2])): solids.append((P[I[g]], 480))
    drop(pb, keep); L = Mesh(); k = Kit(L, L); inside = []
    for T, high in solids:
        y0, y1 = T[..., 1].min(), T[..., 1].max(); y1 = min(y1 - 30, y0 + 110 + high); st = 150 if high < 1e6 else 200; y = y0
        while y < y1:
            z = y + st; cut = []; ym = min((y + z) / 2, T[..., 1].max() - 5)
            for t in T:
                for i in range(3):
                    p, q = t[i], t[(i + 1) % 3]
                    if (p[1] - ym) * (q[1] - ym) < 0: cut.append((p + (q - p) * (ym - p[1]) / (q[1] - p[1]))[[0, 2]])
            if len(cut) >= 3:
                H = sg.MultiPoint(cut).convex_hull.simplify(4)
                if H.geom_type == 'Polygon':
                    R = np.array(sg.polygon.orient(H, 1).exterior.coords)[:-1]; inside.append((H, y, z))
                    for i in range(len(R)): p, q = R[i], R[(i + 1) % len(R)]; k.face(L, 'ice', [(q[0], y, q[1]), (p[0], y, p[1]), (p[0], z, p[1]), (q[0], z, q[1])], WHITE)
            y = z
    i = 'model-1cec7a150176'; S['models'].append(L.model(i, 'Ice Cave: crystal walls (hidden)', False)); S['models'][-1].pop('separate'); S['pieces'].append(dict(uid='p1cec7a15', kind='model', ref=i, label='Ice Cave: crystal walls (hidden)', position=[0, 0, 0], yaw=0, scale=1, solid=True, ground='ice', hidden=True)); print('crystal walls', len(solids), 'crystals', L.tris(), 'faces')
    for p in shade['parts']:
        T = tris(p); c = T.mean(1); d = np.min([np.linalg.norm((c - o) - ((c - o) @ x)[:, None] * x, axis=1) + 1e6 * (abs((c - o) @ x) > w) for (o, x, _), w in zip(gone, (900, 900, 3600, 3600))], 0); nn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); nn = nn[:, 1] / np.maximum(np.linalg.norm(nn, axis=1), 1e-9); flat_ = (np.ptp(T[..., 1], axis=1) < 2) & (nn > .9); drop(p, (d > 440) | flat_)
    for x in [x for A in lists(S) for x in A]:
        q = x['transform']['position']
        stuck = lambda u, w: any(H.distance(sg.Point(u, w)) < 60 and y - 60 < q[1] < z for H, y, z in inside)
        if q[1] < 9000 and any(H.contains(sg.Point(q[0], q[2])) and y - 60 < q[1] < z for H, y, z in inside):  # what stood inside one: beside it
            u = next((q[0] + d * math.cos(o * .5236), q[2] + d * math.sin(o * .5236)) for d in range(40, 900, 20) for o in range(12) if not stuck(q[0] + d * math.cos(o * .5236), q[2] + d * math.sin(o * .5236))); print('out of a crystal:', x.get('name') or x['label'], [round(v) for v in q], [round(v) for v in u]); q[0], q[2] = float(round(u[0])), float(round(u[1]))
def join(m, mesh):  # a mesh's parts into a model
    m['parts'] += mesh.model('model-000000000000', 'x')['parts']
def platforms(S):
    # the floating plates and the cones standing point up under four of them: floes of ice that hang in the air, snow on top,
    # bevelled broken edges, a rough underside narrowing to a point, icicles. The tops where and as wide as they were
    a, b, shade = model(S, 'Ice Cave: crystal beams'), model(S, 'Ice Cave: icicles'), model(S, 'Ice Cave: shadows'); pa, pb = a['parts'][0], b['parts'][0]; P, I, G = pieces(pa); C = arr(pa, 'color', 'u1', 4); keep = np.ones(len(I), bool); top, low = Mesh(), Mesh(); kt, kl = Kit(top, top), Kit(low, low); n = 0
    for g in G:
        X = P[I[g]].reshape(-1, 3); w = np.ptp(X[:, 0])
        if len(g) not in (24, 32) or np.ptp(X[:, 1]) > 130 or w > 700: continue
        keep[g] = False; n += 1; r = np.random.default_rng(300 + n); y = X[:, 1].max(); H = sg.MultiPoint(X[:, [0, 2]]).convex_hull; O = np.array(sg.polygon.orient(H, -1).exterior.segmentize(95 if w > 600 else 80).coords)[:-1]; c = np.array(H.centroid.coords[0]); q = len(O); big = w > 600; kt.r.seed(n); kl.r.seed(n)
        col = C[I[g[0]][0]][:3] / 255; tint = np.clip(col * .42 + np.array((.66, .84, .96)) * .60, 0, 1); deep = tint * (.42, .56, .74); jag = r.uniform(-1, 1, q); jag = jag - jag.mean()
        ring = lambda s, d, j=0., dj=0.: np.stack([c[0] + (O[:, 0] - c[0]) * (s + j * jag), y - d - dj * np.roll(jag, 2), c[1] + (O[:, 1] - c[1]) * (s + j * jag)], 1)
        def poly(k, m, tex, R, col, up): V = R[:, [0, 2]]; J = np.array(kit.earcut.triangulate_float64(V.astype(float), np.array([len(V)]))).reshape(-1, 3); z = np.cross(R[J[:, 1]] - R[J[:, 0]], R[J[:, 2]] - R[J[:, 0]])[:, 1]; J[(z < 0) == up] = J[(z < 0) == up][:, ::-1]; k.raw(m, tex, R, V / kit.PX[tex], col, J, N=(0, 1 if up else -1, 0))
        def band(k, m, A, B, ca, cb, tex='ice'):  # A below B
            for i in range(q):
                j = (i + 1) % q; Z = [A[i], A[j], B[j], B[i]]; cc = [ca, ca, cb, cb]; o = (A[i] + A[j]) / 2 - (c[0], 0, c[1]); nn = np.cross(Z[1] - Z[0], Z[3] - Z[0])
                if nn[0] * o[0] + nn[2] * o[2] < 0: Z, cc = Z[::-1], cc[::-1]
                k.face(m, tex, Z, cc)
        R0, R1, R2 = ring(1, 0), ring(1.02, 16, .012), ring(.95, 74, .05, 10); poly(kt, top, 'ice', R0, tuple(tint), True); band(kt, top, R1, R0, tuple(np.minimum(tint * 1.12, 1)), (1, 1, 1)); band(kt, top, R2, R1, tuple(tint * (.72, .82, .92)), tuple(tint)); poly(kt, top, 'ice', R2, tuple(deep), False)
        s0, s1 = ring(.93, -.5, .05), ring(.84, -15, .06); poly(kt, top, 'snow', s1, (1, 1, 1), True); band(kt, top, s0, s1, (.80, .88, .99), (1, 1, 1), 'snow')
        D = 430 if big else 270; prev, pc = ring(.90, 72, .05, 10), tint * (.66, .78, .90)
        for s, d, j in ((.70, .22, .07), (.50, .42, .08), (.29, .66, .07), (.12, .86, .03)): R = ring(s, 74 + D * d, j, 26 if d < .8 else 8); cc = pc * (1 - .35 * d) + deep * .35 * d; band(kl, low, R, prev, tuple(cc), tuple(pc)); prev, pc = R, cc
        tip = np.array([c[0] + 14 * r.uniform(-1, 1), y - 74 - D, c[1] + 14 * r.uniform(-1, 1)])
        for i in range(q):
            Z = [tip, prev[(i + 1) % q], prev[i]]; o = (prev[i] + prev[(i + 1) % q]) / 2 - (c[0], 0, c[1]); nn = np.cross(Z[1] - Z[0], Z[2] - Z[0]); Z = Z if nn[0] * o[0] + nn[2] * o[2] >= 0 else Z[::-1]; kl.face(low, 'ice', Z, tuple(deep))
        for i in range(0, q, 2): kl.icicles(R2[i], R2[(i + 1) % q], 1, 95)
        for p in shade['parts']: T = tris(p); m = T.mean(1); near_ = (abs(m[:, 1] - y + 40) < 110) & (np.hypot(m[:, 0] - c[0], m[:, 2] - c[1]) < w * .62); drop(p, ~near_)
    assert n == 14, n; drop(pa, keep); P, I, G = pieces(pb); keep = np.ones(len(I), bool); cones = [g for g in G if len(g) == 25 and np.ptp(P[I[g]].reshape(-1, 3)[:, 0]) > 600]; assert len(cones) == 4
    for g in cones: keep[g] = False
    drop(pb, keep); join(a, top); join(b, low); print('platforms', n, top.tris(), low.tris())
def camps(S):
    # the box in the air by the tent onto the snow; the elves' benches narrow enough for their legs to hang over the front
    import town
    M = {m['id']: m for m in S['models']}; G = town.Ground(town.tris_of(M, S['pieces'], lambda p: p.get('solid') and 'town' not in p['label'])); x, z = -2180, 9600
    y = min(max(h for h in G.ys(x + a * 160, z + b * 160) if h < 200) for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1), (0, 0)))
    shift(S, (-2295, 53, 9935), (-2055, 306, 10175), (-2175, 53, 10055), 45, (x + 2175, y - 4 - 53, z - 10055))
    k = 72 / 110
    def seat(name, at):
        for L in lists(S): t = next(a['transform'] for a in L if a.get('name') == name); t['position'] = at
    shift(S, (-1965, 53, 9750), (-1485, 99, 9860), (-1725, 99, 9805), 0, (-205, -25, -35), (290 / 480, 100 / 46, k)); seat('Sitting elf 3', [-1930, 74, 9754])  # (clear of the tent, whose side it went through)
    shift(S, (6640, 1600, -2735), (7160, 1646, -2625), (6900, 1646, -2680), 0, (0, 0, 0), (1, 1, k)); seat('Sitting elf 1', [6900, 1646, -2696])
    shift(S, (7040, 1600, -3155), (7560, 1646, -3045), (7300, 1646, -3100), 90, (0, 0, 0), (1, 1, k)); seat('Sitting elf 2', [7284, 1646, -3100])
def enemies(S):
    # the mod's cave trolls on the broad decks and toy soldiers in pairs, where no enemy was within 2000 (Allebale, Dec 29)
    import copy
    trolls = [(9000, -3357, 3000, 270), (10600, -3357, -1800, 270), (-6000, -3009, -6900, 45), (-10200, -3009, -4000, 90), (-13400, -32, 3800, 90), (-5800, -3009, -11800, 0)]
    men = [(10400, -3357, 8000, 225), (4900, -3357, 6400, 180), (2600, -3009, -10400, 0), (-1800, -3009, -10200, 0), (10000, -3357, -8600, 315), (2200, -2640, 9600, 180), (-12200, -3009, -400, 90), (8600, -3357, -5000, 270)]
    for A in lists(S):
        like = next(a for a in A if (a.get('name') or '').startswith('Gingerbread ')); put = lambda uid, name, x, y, z, turn: A.append(dict(copy.deepcopy(like), uid=uid, name=name, transform=dict(position=[round(x), y, round(z)], rotation=[0, turn, 0], scale=[1, 1, 1])))
        for i, (x, y, z, t) in enumerate(trolls): put('l176-troll-%d' % i, 'Cave troll %d' % (i + 1), x, y, z, t)
        for i, (x, y, z, t) in enumerate(men):
            for s in (0, 1): d = 110 * (1 if s else -1); put('l176-soldier-%d-%d' % (i, s), 'Toy soldier %d' % (2 * i + s + 1), x + d * math.cos(math.radians(t)), y, z - d * math.sin(math.radians(t)), t)
def run(S):
    cavern(S); path = slide(S); slide_sides(S, path); print('floes', floes(S)); water(S); print('shadows', shadows(S, path)); g = holes.GL()
    for turn in range(2):
        old = {m['id'] for m in S['models'] if 'town' not in m['label']}; f, i = holes.seen(g, S, 3, 350, seed=turn + 1, maxbad=.15, closed=True); f = {k: v for k, v in f.items() if k[0] in old and 'lake' not in next(m['label'] for m in S['models'] if m['id'] == k[0])}
        if turn == 0: print('caps', holes.fix(S, f)[0])
        else: print('backs', holes.backs(S, {k: v for k, v in f.items() if not next(m['label'] for m in S['models'] if m['id'] == k[0]).startswith(('Ice Cave: the cavern', 'Ice Cave: shadows'))}))
    camps(S); crystals(S); platforms(S); walls(S); enemies(S)
    for m in S['models']: holes.tidy(m); m['label'] = m['label'][:60]
