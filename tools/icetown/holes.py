# Holes in a level's own models: draws the level from where Mario and the camera can be, notes each face seen from behind,
# caps the open ends of hollow things (a drum without its end) and gives the rest a back
import moderngl, numpy as np, json, base64, io, math, collections, sys
import mapbox_earcut as earcut
from PIL import Image
def arr(p, k, t, w): return np.frombuffer(base64.b64decode(p[k]), t).reshape(-1, w)
def place(P, q):
    y = math.radians(q.get('yaw') or 0); c, n = math.cos(y), math.sin(y); s = q.get('scale') or 1; P = np.asarray(P, float); return np.stack([P[:, 0] * c + P[:, 2] * n, P[:, 1], -P[:, 0] * n + P[:, 2] * c], 1) * s + np.array(q['position'], float)
class GL:
    def __init__(s, res=128):
        s.res = res; s.c = moderngl.create_context(standalone=True, backend='egl')
        s.p = s.c.program(vertex_shader='#version 330\nin vec3 p; in vec2 t; in uint i; uniform mat4 M; flat out uint id; out vec2 uv; void main(){gl_Position=M*vec4(p,1);id=i;uv=t;}',
                          fragment_shader='#version 330\nflat in uint id; in vec2 uv; uniform sampler2D s; uniform int cut; uniform int back; out uint o; void main(){ if(cut==1&&texture(s,uv).a<0.5) discard; o = back==1 ? id : 0xffffffffu; }')
        s.t = s.c.texture((res, res), 1, dtype='u4'); s.f = s.c.framebuffer([s.t], s.c.depth_renderbuffer((res, res)))
    def load(s, S, ep, skip=()):
        s.b = []; s.map = []; n = 1; M = {m['id']: m for m in S['models']}; tex = {}; walk = []
        for q in S['pieces']:
            if q['kind'] != 'model' or q.get('hidden') or isinstance(q.get('group'), int) or (q.get('episodes') is not None and ep not in q['episodes']) or abs(q['position'][0]) > 50000: continue
            for k, p in enumerate(M[q['ref']]['parts']):
                I = arr(p, 'index', '<u4', 3); P = place(arr(p, 'position', '<f4', 3), q)[I.ravel()]; U = arr(p, 'uv', '<f4', 2)[I.ravel()]; ids = np.repeat(np.arange(n, n + len(I), dtype='u4'), 3); s.map.append((n, len(I), q['ref'], k)); n += len(I); cut = bool(p.get('cutout')); key = p['png'] if cut else None
                if cut and key not in tex: im = Image.open(io.BytesIO(base64.b64decode(p['png']))).convert('RGBA'); tex[key] = s.c.texture(im.size, 4, im.tobytes())
                d = np.zeros(len(P), dtype=[('p', '3f4'), ('t', '2f4'), ('i', 'u4')]); d['p'] = P; d['t'] = U; d['i'] = ids; s.b.append((s.c.vertex_array(s.p, [(s.c.buffer(d.tobytes()), '3f4 2f4 1u4', 'p', 't', 'i')]), tex.get(key), cut, bool(p.get('twoSided'))))
                if q.get('solid') and q.get('ground') not in ('water', 'death-plane', 'hurt', 'enemy-wall'): walk.append(P.reshape(-1, 3, 3))
        T = np.concatenate(walk); N = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); A = np.linalg.norm(N, axis=1); ok = (N[:, 1] > .5 * A) & (A > 1); s.T, s.A = T[ok], np.minimum(A[ok], 3e6)
    def view(s, e, d, up):
        c = s.c; d, up = np.array(d, float), np.array(up, float); r = np.cross(d, up); V = np.eye(4); V[0, :3] = r; V[1, :3] = up; V[2, :3] = -d; V[:3, 3] = -V[:3, :3] @ e; nn, ff = 10, 300000; Pm = np.zeros((4, 4)); Pm[0, 0] = Pm[1, 1] = 1; Pm[2, 2] = (ff + nn) / (nn - ff); Pm[2, 3] = 2 * ff * nn / (nn - ff); Pm[3, 2] = -1
        s.p['M'].write((Pm @ V).T.astype('f4').tobytes()); s.f.use(); s.f.clear(depth=1); s.t.write(b'\0' * (s.res ** 2 * 4)); c.enable(moderngl.DEPTH_TEST)
        for back in (0, 1):
            c.enable(moderngl.CULL_FACE); c.cull_face = 'front' if back else 'back'; s.p['back'] = back; c.polygon_offset = (2., 16.) if back else (0., 0.)
            for v, t, cut, two in s.b:
                if two and back: continue
                s.p['cut'] = int(cut); 
                if t: t.use(0)
                v.render()
        c.polygon_offset = (0., 0.); return np.frombuffer(s.t.read(), 'u4')
D6 = [((1, 0, 0), (0, 1, 0)), ((-1, 0, 0), (0, 1, 0)), ((0, 0, 1), (0, 1, 0)), ((0, 0, -1), (0, 1, 0)), ((0, 1, 0), (0, 0, 1)), ((0, -1, 0), (0, 0, 1))]
def seen(gl, S, ep, n, seed=1, maxbad=.08, closed=False, maxdir=1.):
    # faces whose backs show: {(model, part): Counter(triangle: pixels)}, and what share of the views saw any
    gl.load(S, ep); r = np.random.default_rng(seed); i = r.choice(len(gl.T), n, p=gl.A / gl.A.sum()); u = r.random((n, 2)); u = np.where(u.sum(1, keepdims=True) > 1, 1 - u, u); P = gl.T[i, 0] + (gl.T[i, 1] - gl.T[i, 0]) * u[:, :1] + (gl.T[i, 2] - gl.T[i, 0]) * u[:, 1:]; P[:, 1] += r.choice([150, 150, 400, 900], n)
    hit = np.zeros(gl.map[-1][0] + gl.map[-1][1], int); good = some = 0; views = []; gaps = []
    for p in P:
        im = [gl.view(p, d, up) for d, up in D6]; a = np.concatenate(im); b = (a != 0xffffffff) & (a != 0); bg = (a == 0).mean()
        if max(((q != 0xffffffff) & (q != 0)).mean() for q in im) > maxdir or b.mean() > maxbad or (closed and bg > .3): continue
        good += 1; k = int(b.sum())
        if closed and bg > 0: gaps.append((bg, p))
        if k: some += 1; np.add.at(hit, a[b], 1); views.append((k, p))
    out = {}
    for n0, c, ref, k in gl.map:
        h = hit[n0:n0 + c]; w = np.nonzero(h)[0]
        if len(w): out[(ref, k)] = collections.Counter({int(j): int(h[j]) for j in w})
    return out, dict(good=good, some=some, views=sorted(views, key=lambda v: -v[0]), gaps=sorted(gaps, key=lambda v: -v[0]))
def drop(p, keep):
    # a part with only the triangles kept, and the corners they use
    I = arr(p, 'index', '<u4', 3)[keep]; v, inv = np.unique(I.ravel(), return_inverse=True); e = lambda a, t: base64.b64encode(np.ascontiguousarray(a).astype(t).tobytes()).decode()
    for k, t, w in (('position', '<f4', 3), ('normal', '<f4', 3), ('uv', '<f4', 2), ('color', 'u1', 4)): p[k] = e(arr(p, k, t, w)[v], t)
    p['index'] = e(inv.reshape(-1, 3), '<u4')
def newell(P): Q = np.roll(P, -1, 0); return np.array([((P[:, 1] - Q[:, 1]) * (P[:, 2] + Q[:, 2])).sum(), ((P[:, 2] - Q[:, 2]) * (P[:, 0] + Q[:, 0])).sum(), ((P[:, 0] - Q[:, 0]) * (P[:, 1] + Q[:, 1])).sum()])
def own_corner(L, q, own, ref):
    e = own[(L[(q + 1) % len(L)], L[q])]; k, j, t = ref[e[0]]; return k, int(t[(e[1] + 1) % 3])
def skin(P):
    # the least area triangles over a closed line of points
    n = len(P); W = np.zeros((n, n)); K = np.zeros((n, n), int)
    for g in range(2, n):
        for i in range(n - g):
            j = i + g; m = np.arange(i + 1, j); a = np.linalg.norm(np.cross(P[m] - P[i], P[j] - P[i]), axis=1) + W[i, m] + W[m, j]; q = int(a.argmin()); W[i, j] = a[q]; K[i, j] = m[q]
    out = []; st = [(0, n - 1)]
    while st:
        i, j = st.pop()
        if j - i < 2: continue
        m = K[i, j]; out.append((i, m, j)); st += [(i, m), (m, j)]
    return np.array(out)
def loops(m, bad, maxsize=600):
    # caps for the open ends of the shapes the bad faces belong to: (part, [corner refs (part, vertex)] ) polygons
    key = {}; tri = []; ref = []
    for k, p in enumerate(m['parts']):
        P = arr(p, 'position', '<f4', 3); I = arr(p, 'index', '<u4', 3); K = [tuple(q) for q in np.round(P / .5).astype(int)]
        for j, t in enumerate(I): v = [key.setdefault(K[x], len(key)) for x in t]; tri.append(v); ref.append((k, j, t))
    par = list(range(len(key)))
    def f(x):
        while par[x] != x: par[x] = par[par[x]]; x = par[x]
        return x
    for v in tri: a = f(v[0]); par[f(v[1])] = a; par[f(v[2])] = a
    badc = {f(tri[i][0]) for i, (k, j, t) in enumerate(ref) if (k, j) in bad}; pts = {v: np.array(q, float) * .5 for q, v in key.items()}; comp = collections.defaultdict(list)
    for i, v in enumerate(tri):
        if f(v[0]) in badc: comp[f(v[0])].append(i)
    caps = []; closed = set()
    for c, T in comp.items():
        E = collections.Counter(); own = {}
        for i in T:
            v = tri[i]
            for e in range(3): a, b = v[e], v[(e + 1) % 3]; E[(a, b)] += 1; own[(a, b)] = (i, e)
        op = [(a, b) for (a, b), n in E.items() if a != b and n > E.get((b, a), 0)]
        if not op: closed.add(c); continue
        nx = collections.defaultdict(list); [nx[a].append(b) for a, b in op]; all_ = np.array([pts[v] for v in {v for i in T for v in tri[i]}]); used = set()
        for a, b in op:
            if (a, b) in used: continue
            path = [a]; cur = (a, b); ok = False
            while cur not in used and len(path) < 80:
                used.add(cur); 
                if cur[1] == a: ok = True; break
                path.append(cur[1]); n = [q for q in nx[cur[1]] if (cur[1], q) not in used]
                if not n: break
                cur = (cur[1], n[0])
            if not ok or len(path) < 3: continue
            L = path[::-1]; P = np.array([pts[v] for v in L]); n = newell(P); l = np.linalg.norm(n); size = np.ptp(P, 0).max()
            if l < 1 or (size > maxsize and abs(((P - P.mean(0)) @ (n / l))).max() < size * .06): continue
            n = n / l; o = P.mean(0); flat = abs((P - o) @ n).max(); depth = -((all_ - o) @ n).min()
            if flat > max(3, size * .06):  # a bent opening: the smallest skin over it
                if 4 <= len(L) <= 64: crn = [own_corner(L, q, own, ref) for q in range(len(L))]; caps.append((ref[own[(L[1], L[0])][0]][0], crn, P, None))
                continue
            if depth < size * .06 or ((all_ - o) @ n).max() > max(4, size * .1) or n[1] > .7: continue
            crn = []
            for q, v in enumerate(L):  # each corner's look from a face beside the opening
                e = own[(L[(q + 1) % len(L)], v)]; k, j, t = ref[e[0]]; crn.append((k, int(t[(e[1] + 1) % 3])))
            caps.append((ref[own[(L[1], L[0])][0]][0], crn, P, n)); 
    return caps
def append(p, P, N, U, C, I):
    e = lambda a, t: base64.b64encode(np.ascontiguousarray(a).astype(t).tobytes()).decode(); n = len(arr(p, 'position', '<f4', 3)); j = lambda k, t, w, x: e(np.concatenate([arr(p, k, t, w), np.asarray(x).astype(t).reshape(-1, w)]), t); p['position'], p['normal'], p['uv'], p['color'], p['index'] = j('position', '<f4', 3, P), j('normal', '<f4', 3, N), j('uv', '<f4', 2, U), j('color', 'u1', 4, C), j('index', '<u4', 3, np.asarray(I) + n)
def host(S, m, solid):
    return m
def fix(S, found, minpx=3, log=print, grow=True, dark=.72):
    M = {m['id']: m for m in S['models']}; by = collections.defaultdict(set); caps_n = back_n = 0
    for (r, k), c in found.items():
        for j, px in c.items():
            if px >= minpx: by[r].add((k, j))
    res = {}
    for r, bad in by.items():
        m = M[r]; caps = loops(m, bad); 
        for k, crn, P, n in caps:
            p = m['parts'][k]
            if n is None:
                I = skin(P); fn = np.cross(P[I[:, 1]] - P[I[:, 0]], P[I[:, 2]] - P[I[:, 0]]); fn /= np.maximum(np.linalg.norm(fn, axis=1), 1e-9)[:, None]; keep = np.linalg.norm(fn, axis=1) > .5; I, fn = I[keep], fn[keep]; F = I.ravel()
                U = np.array([arr(m['parts'][q], 'uv', '<f4', 2)[v] for q, v in crn])[F]; C = np.array([arr(m['parts'][q], 'color', 'u1', 4)[v] for q, v in crn])[F]; append(p, P[F], np.repeat(fn, 3, 0), U, C, np.arange(len(F)).reshape(-1, 3)); caps_n += len(I); continue
            a = np.cross(n, (0, 1, 0) if abs(n[1]) < .9 else (1, 0, 0)); a /= np.linalg.norm(a); b = np.cross(n, a); V = np.stack([P @ a, P @ b], 1); I = np.array(earcut.triangulate_float64(V, np.array([len(V)]))).reshape(-1, 3)
            if not len(I): continue
            e1, e2 = V[I[:, 1]] - V[I[:, 0]], V[I[:, 2]] - V[I[:, 0]]; w = e1[:, 0] * e2[:, 1] - e1[:, 1] * e2[:, 0]; I[w < 0] = I[w < 0][:, ::-1]
            U = [arr(m['parts'][q], 'uv', '<f4', 2)[v] if q == k else arr(p, 'uv', '<f4', 2)[0] for q, v in crn]; C = [arr(m['parts'][q], 'color', 'u1', 4)[v] for q, v in crn]; append(p, P, np.tile(n, (len(P), 1)), U, C, I); caps_n += len(I)
        res[r] = (bad, len(caps))
    return caps_n, res
def backs(S, found, minpx=2, dark=.72):
    # what still shows its back gets one, the same picture a little darker
    M = {m['id']: m for m in S['models']}; n = 0
    for (r, k), c in found.items():
        J = np.array(sorted(j for j, px in c.items() if px >= minpx), int); 
        if not len(J): continue
        p = M[r]['parts'][k]; I = arr(p, 'index', '<u4', 3)[J]; v, inv = np.unique(I.ravel(), return_inverse=True); I2 = inv.reshape(-1, 3)[:, ::-1]; C = arr(p, 'color', 'u1', 4)[v].astype(float).copy(); C[:, :3] *= dark; append(p, arr(p, 'position', '<f4', 3)[v], -arr(p, 'normal', '<f4', 3)[v], arr(p, 'uv', '<f4', 2)[v], C.round(), I2); n += len(J)
    return n
def tidy(m): m['triangles'] = int(sum(len(arr(p, 'index', '<u4', 3)) for p in m['parts']))
