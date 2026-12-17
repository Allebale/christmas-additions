# Level 157 from 156 (Allebale, Dec 17): the toy train's track in the level (Santa's Workshop's decorations, white unlit part
# 6, vertex colours), as the mod drew it (it drew it every frame and the frame rate fell): the loop through the
# "Toy train N" markers, corners rounded (600 quadratic curves), two rails 100 apart on sleepers every 80
import json, base64, sys, math, numpy as np
src, out = sys.argv[1], sys.argv[2]
L = json.load(open(src))
def arr(p, k, dt, w): return np.frombuffer(base64.b64decode(p[k]), dt).reshape(-1, w).copy()
def put(p, k, a): p[k] = base64.b64encode(np.ascontiguousarray(a).tobytes()).decode()
S = L['sublevels'][0]
corners = []
for i in range(1, 33):
    a = [x for x in S['added'] if x.get('name') == f'Toy train {i}']
    if a: corners.append(np.array(a[0]['transform']['position'], float))
n = len(corners); assert n >= 3
path = []
for i in range(n):
    c, a, b = corners[i], corners[(i - 1) % n], corners[(i + 1) % n]
    da, db = a - c, b - c; la, lb = math.hypot(da[0], da[2]), math.hypot(db[0], db[2])
    r = min(600, 0.5 * min(la, lb)); p0 = c + da * r / max(la, 1); p1 = c + db * r / max(lb, 1)
    for k in range(11):
        t = k / 10; u = 1 - t; path.append(p0 * u * u + c * 2 * u * t + p1 * t * t)
path.append(path[0])
tp = []
for i in range(len(path) - 1):
    d = path[i + 1] - path[i]; l = math.hypot(d[0], d[2]); steps = max(1, math.ceil(l / 40))
    for k in range(steps): tp.append(path[i] + d * k / steps)
tp.append(tp[0]); tp = np.array(tp)
at = np.concatenate([[0], np.cumsum(np.hypot(*(np.diff(tp, axis=0)[:, [0, 2]].T)))])
total = at[-1]
def point(s):
    s = s % total; i = min(max(np.searchsorted(at, s, 'right'), 1), len(tp) - 1)
    a, b = tp[i - 1], tp[i]; t = (s - at[i - 1]) / max(1e-3, at[i] - at[i - 1]); d = b - a; d = d / max(np.linalg.norm(d), 1e-9)
    return a + (b - a) * t, d
P, C, I = [], [], []
def quad(q, col):
    b = len(P); P.extend(q); C.extend([col] * 4); I.extend([[b, b + 1, b + 2], [b, b + 2, b + 3]])
RAIL = np.array([150, 150, 160]); SLEEPER = np.array([120, 78, 44])
up14 = np.array([0, 14, 0.]); up6 = np.array([0, 6, 0.])
# rails: the path's points where it turns (straights one long piece), each side a strip
keep = [0]
for i in range(1, len(tp) - 1):
    d0 = tp[i] - tp[keep[-1]]; d1 = tp[i + 1] - tp[i]
    d0 /= max(np.linalg.norm(d0), 1e-9); d1 /= max(np.linalg.norm(d1), 1e-9)
    if np.dot(d0, d1) < 0.99999: keep.append(i)
keep.append(len(tp) - 1)
pts = tp[keep]
sides = []
for i in range(len(pts)):
    d = pts[(i + 1) % (len(pts) - 1)] - pts[i - 1 if i > 0 else len(pts) - 2]; d /= max(np.linalg.norm(d), 1e-9)
    sides.append(np.array([d[2], 0, -d[0]]))
for i in range(len(pts) - 1):
    a, b, sa, sb = pts[i], pts[i + 1], sides[i], sides[i + 1]
    for sg in (-1, 1):
        a0, a1, b0, b1 = a + sa * (sg * 50 - 5), a + sa * (sg * 50 + 5), b + sb * (sg * 50 - 5), b + sb * (sg * 50 + 5)
        quad([a0 + up14, b0 + up14, b1 + up14, a1 + up14], RAIL)
        quad([a0, b0, b0 + up14, a0 + up14], RAIL * 0.75)
        quad([a1 + up14, b1 + up14, b1, a1], RAIL * 0.75)
ns = 0
for s in np.arange(0, total - 40, 80):
    c, d = point(s); sa = np.array([d[2], 0, -d[0]]); f = d * 16; side = sa * 75
    p0, p1, p2, p3 = c - side - f, c - side + f, c + side + f, c + side - f
    quad([p0 + up6, p1 + up6, p2 + up6, p3 + up6], SLEEPER)
    quad([p0, p0 + up6, p3 + up6, p3], SLEEPER * 0.75)
    quad([p2, p2 + up6, p1 + up6, p1], SLEEPER * 0.75); ns += 1
P = np.array(P); C = np.array(C); I = np.array(I)
# faces up/out: each quad's winding checked against its wanted normal (up for tops, out for sides) is left as the mod had it
DEC = [m for m in S['models'] if m['label'].startswith("Santa's Workshop: decorations")][0]
pc = [p for p in S['pieces'] if p.get('ref') == DEC['id']]; assert len(pc) == 1 and pc[0].get('episodes') is None
o = np.array(pc[0].get('position', [0, 0, 0]), float)
p6 = DEC['parts'][6]
PP = arr(p6, 'position', '<f4', 3); NN = arr(p6, 'normal', '<f4', 3); UU = arr(p6, 'uv', '<f4', 2); CC = arr(p6, 'color', 'u1', 4); II = arr(p6, 'index', '<u4', 3)
T = P[I]; fn = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); fn /= np.maximum(np.linalg.norm(fn, axis=1, keepdims=True), 1e-9)
VN = np.zeros_like(P)
for k in range(3): VN[I[:, k]] = fn
base = len(PP)
put(p6, 'position', np.concatenate([PP, (P - o).astype('<f4')]).astype('<f4'))
put(p6, 'normal', np.concatenate([NN, VN.astype('<f4')]).astype('<f4'))
put(p6, 'uv', np.concatenate([UU, np.full((len(P), 2), 0.5, '<f4')]).astype('<f4'))
put(p6, 'color', np.concatenate([CC, np.concatenate([C.clip(0, 255), np.full((len(P), 1), 255)], 1).astype('u1')]).astype('u1'))
put(p6, 'index', np.concatenate([II, (I + base).astype('<u4')]).astype('<u4'))
DEC['triangles'] = int(sum(len(base64.b64decode(p['index'])) // 12 for p in DEC['parts']))
print('track', round(total), 'round,', len(pts), 'rail points,', ns, 'sleepers,', len(P), 'corners,', len(I), 'triangles')
for r in L['requires']:
    if r['id'] == 'christmas-additions': r['version'] = '1.14.4'
json.dump(L, open(out, 'w'))
