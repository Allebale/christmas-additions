# The Ice Cave itself: gaps closed (round the shaft in the ceiling, the ledges' ends, under the lake), the slide one smooth
# trough, ice floes with thickness, water with a picture of its own, shadows only where something is under them
import numpy as np, math, collections, base64, io
import shapely.geometry as sg, shapely.ops as so
import holes, kit
from holes import arr, append, drop
from kit import Mesh, Kit
def model(S, start): return next(m for m in S['models'] if m['label'].startswith(start))
def piece(S, m): return next(p for p in S['pieces'] if p['kind'] == 'model' and p['ref'] == m['id'])
def tris(p): return arr(p, 'position', '<f4', 3)[arr(p, 'index', '<u4', 3)].astype(float)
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
        drop(p, keep); c = arr(p, 'color', 'u1', 4).astype(float); c[:, :3] = np.minimum(c[:, :3] * (.90, .98, 1.10), 255); p['color'] = base64.b64encode(c.round().astype('u1').tobytes()).decode()  # (shade on snow is blue, not grey)
    m['parts'] = [p for p in m['parts'] if len(tris(p))]; holes.tidy(m); return n0, m['triangles']
def slide_sides(S, path):
    # the old slide's walls had backs of their own among the crystals
    m = model(S, 'Ice Cave: icicles')
    for p in m['parts']:
        c = tris(p).mean(1); d = np.min([np.hypot(c[:, 0] - q[0], c[:, 2] - q[2]) + 1e6 * (abs(c[:, 1] - q[1] - 120) > 220) for q in path], 0); drop(p, d > 520)
    m['parts'] = [p for p in m['parts'] if len(tris(p))]; holes.tidy(m)
def run(S):
    cavern(S); path = slide(S); slide_sides(S, path); print('floes', floes(S)); water(S); print('shadows', shadows(S, path)); g = holes.GL()
    for turn in range(2):
        old = {m['id'] for m in S['models'] if 'town' not in m['label']}; f, i = holes.seen(g, S, 3, 350, seed=turn + 1, maxbad=.15, closed=True); f = {k: v for k, v in f.items() if k[0] in old and 'lake' not in next(m['label'] for m in S['models'] if m['id'] == k[0])}
        if turn == 0: print('caps', holes.fix(S, f)[0])
        else: print('backs', holes.backs(S, {k: v for k, v in f.items() if not next(m['label'] for m in S['models'] if m['id'] == k[0]).startswith(('Ice Cave: the cavern', 'Ice Cave: shadows'))}))
    for m in S['models']: holes.tidy(m); m['label'] = m['label'][:60]
