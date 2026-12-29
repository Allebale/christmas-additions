# The Ice Cave's town: the old houses and floors read from the level, own ones built in their places
import sys, json, math, numpy as np
from houses import *
import shapely.geometry as sg, shapely.ops as so
WATER = -4000
def tris_of(M, pieces, want):
    out = []; ar = lambda p, k, t, w: np.frombuffer(base64.b64decode(p[k]), t).reshape(-1, w)
    for p in pieces:
        if p['kind'] != 'model' or not want(p): continue
        for q in M[p['ref']]['parts']: out.append(ar(q, 'position', '<f4', 3)[ar(q, 'index', '<u4', 3)].astype(float) + np.array(p['position'], float))
    return np.concatenate(out)
class Ground:
    # heights of upward faces under a point
    def __init__(s, T, cell=600):
        n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); n /= np.maximum(np.linalg.norm(n, axis=1), 1e-9)[:, None]; s.T = T[n[:, 1] > .05]; s.c = cell; s.g = {}
        for i, t in enumerate(s.T):
            a, b = (t.min(0) // cell).astype(int), (t.max(0) // cell).astype(int)
            for x in range(a[0], b[0] + 1):
                for z in range(a[2], b[2] + 1): s.g.setdefault((x, z), []).append(i)
    def ys(s, x, z):
        i = s.g.get((int(x // s.c), int(z // s.c)))
        if not i: return []
        t = s.T[i]; a, b, c = t[:, 0], t[:, 1], t[:, 2]; d = (b[:, 2] - c[:, 2]) * (a[:, 0] - c[:, 0]) + (c[:, 0] - b[:, 0]) * (a[:, 2] - c[:, 2]); d = np.where(abs(d) < 1e-3, 1e18, d)
        u = ((b[:, 2] - c[:, 2]) * (x - c[:, 0]) + (c[:, 0] - b[:, 0]) * (z - c[:, 2])) / d; v = ((c[:, 2] - a[:, 2]) * (x - c[:, 0]) + (a[:, 0] - c[:, 0]) * (z - c[:, 2])) / d; m = (u > -1e-6) & (v > -1e-6) & (u + v < 1 + 1e-6); return sorted((u * a[:, 1] + v * b[:, 1] + (1 - u - v) * c[:, 1])[m], reverse=True)
    def below(s, x, z, y): return next((h for h in s.ys(x, z) if h <= y + 20), None)
FOOT = {'Boathouse row': (-530, 530, -2920, 2640), 'Brick tower': (-440, 590, -750, 280), 'Plaza shop': (-510, 510, -1620, 1500), 'Harbor tower': (-530, 530, -450, 610), 'Brown-roofed house': (-520, 520, -1500, 1500), 'Green-roofed tower': (-380, 380, -380, 380), 'Shine Gate': (-1420, 1420, -500, 500), 'Bell tower hall': (-3440, 3390, -660, 1000), 'Spire tower': (-1060, 1060, -620, 510)}
def world(pos, yaw, x, z): c, n = math.cos(math.radians(yaw)), math.sin(math.radians(yaw)); return pos[0] + x * c + z * n, pos[2] - x * n + z * c
def footpoly(p): r = FOOT[p['label']]; return sg.Polygon([world(p['position'], p.get('yaw') or 0, x, z) for x, z in ((r[0], r[2]), (r[1], r[2]), (r[1], r[3]), (r[0], r[3]))])
def build(S, log=print):
    M = {m['id']: m for m in S['models']}; G = Ground(tris_of(M, S['pieces'], lambda p: p['solid'] and 'lake' not in p['label']))
    hs = [p for p in S['pieces'] if p['kind'] == 'prefab']; fl = [p for p in S['pieces'] if p['kind'] == 'floor']; assert len(hs) + len(fl) and all(p['label'] in KIND for p in hs)
    solid, deco1, deco2 = Mesh(), Mesh(), Mesh(); feet = []; allf = [(footpoly(p).buffer(-20), p['position'][1], p['label'], n) for n, p in enumerate(hs)]; TOP = {'Boathouse row': 1850, 'Brick tower': 2000, 'Plaza shop': 1000, 'Harbor tower': 1500, 'Brown-roofed house': 1080, 'Green-roofed tower': 1400, 'Shine Gate': 0, 'Bell tower hall': 1400, 'Spire tower': 1200}; skip = set(); two = {}
    for i, p in enumerate(hs):  # a house stood on another one: one house, higher
        for j, q in enumerate(hs):
            if i != j and p['label'] == q['label'] == 'Brown-roofed house' and math.dist((p['position'][0], p['position'][2]), (q['position'][0], q['position'][2])) < 60 and p['position'][1] > q['position'][1]: skip.add(i); two[j] = 2
    for i, p in enumerate(hs):
        if i in skip: continue
        pos, yaw = p['position'], p.get('yaw') or 0; r = FOOT[p['label']]; y = pos[1]; low = y
        for a in np.linspace(0, 1, 9):
            for b in np.linspace(0, 1, 9):
                x, z = world(pos, yaw, r[0] + (r[1] - r[0]) * a, r[2] + (r[3] - r[2]) * b); h = G.below(x, z, y); low = min(low, h if h is not None else WATER - 500)
        dn = max(60, min(y - low + 60, y - (WATER - 500))); light = np.array((.96, .98, 1.04)); k = Kit(solid, deco1 if len(feet) % 2 == 0 else deco2, light); k.hide = lambda q, i=i: any(o != i and b < q[1] < b + TOP[l] and f.contains(sg.Point(q[0], q[2])) for f, b, l, o in allf) or any(q[1] < h < q[1] + 900 for h in G.ys(q[0], q[2])) and not any(q[1] - 2600 < h < q[1] for h in G.ys(q[0], q[2])); k.at(pos, yaw, 100 + i)
        kw = dict(storeys=two.get(i, 1)) if p['label'] == 'Brown-roofed house' else {}; KIND[p['label']](k, dn, var=i, **kw); feet.append(footpoly(p)); log(p['label'], pos, 'down', round(dn))
    return solid, deco1, deco2, feet, fl, G
def walkways(fl, feet, G, solid, deco, log=print, things=None):
    # the floors, joined where they meet at one height: planks on beams, edges in snow, posts with lanterns and lights between them
    byy = {}
    for p in fl:
        sx, _, sz = p.get('size') or (1600, 100, 1600); s = p.get('scale') or 1; s = s if isinstance(s, list) else [s] * 3; c = p['position']; a = [world(c, p.get('yaw') or 0, x * sx / 2 * s[0], z * sz / 2 * s[2]) for x, z in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; byy.setdefault(round(c[1]), []).append(sg.Polygon(a))
    decks = [(y, so.unary_union(ps)) for y, ps in byy.items()]; things = things or G
    def clear(q, y, up=440, r=70):  # nothing of the cave (ice, hills, crystals) nor another deck where a post, a light or the snow would be
        return not any(-12 < h - y < up for a, b in ((0, 0), (r, 0), (-r, 0), (0, r), (0, -r)) for h in things.ys(q[0] + a, q[2] + b)) and not any(5 < d - y < up + 100 and U.intersects(sg.Point(q[0], q[2])) for d, U in decks) and any(h < y + 1 for h in G.ys(q[0], q[2]))
    k = Kit(solid, deco, np.array((.95, .97, 1.05))); k.at((0, 0, 0), 0, 7); houses = so.unary_union(feet); near_houses = houses.buffer(150); wood = (.98, .92, .88)
    import shapely
    for y, ps in sorted(byy.items()):
        U = so.unary_union([q.buffer(24, join_style=2) for q in ps]).buffer(-24, join_style=2).simplify(2)
        for P in getattr(U, 'geoms', [U]):
            log('walkway', y, 'area', round(P.area / 1e6, 2), 'holes', len(P.interiors), [round(v) for v in P.bounds]); P = sg.polygon.orient(P, 1); pc = shapely.constrained_delaunay_triangles(P) if False else None
            rings = [np.array(P.exterior.coords)[:-1]] + [np.array(h.coords)[:-1] for h in P.interiors]; V = np.concatenate(rings); I = np.array(earcut.triangulate_float64(V, np.cumsum([len(r) for r in rings]))).reshape(-1, 3); a = V[I]; e1, e2 = a[:, 1] - a[:, 0], a[:, 2] - a[:, 0]; ar = e1[:, 0] * e2[:, 1] - e1[:, 1] * e2[:, 0]; I[ar > 0] = I[ar > 0][:, ::-1]  # (x, z): up is clockwise
            U2 = np.stack([V[:, 0] / 560, V[:, 1] / 560], 1); k.raw(solid, 'planks', [(x, y, z) for x, z in V], U2, wood, I, N=(0, 1, 0)); k.raw(solid, 'planks', [(x, y - 100, z) for x, z in V], U2, (.4, .42, .55), I[:, ::-1], N=(0, -1, 0))
            stood = []
            for r in rings:
                n = len(r); run = 0; posts = []
                for i in range(n):
                    a, b = r[i], r[(i + 1) % n]; L = math.dist(a, b); d = (b - a) / L; out = np.array([d[1], -d[0]])  # ring ccw in (x, z): outside to the right
                    f = lambda t, h, o=0.: (a[0] + d[0] * t + out[0] * o, h, a[1] + d[1] * t + out[1] * o)
                    k.face(solid, 'planks', [f(L, y - 100), f(0, y - 100), f(0, y), f(L, y)], (.72, .66, .66)); m = max(1, round(L / 800)); free = lambda t, up=440: not near_houses.contains(sg.Point(f(t, 0)[0], f(t, 0)[2])) and clear(f(t, 0, -46), y, up)
                    # snow along the edge, broken where houses stand
                    sn = max(1, round(L / 260)); w = [k.r.uniform(30, 150) for _ in range(sn + 1)]
                    for q in range(sn):
                        t0, t1 = L * q / sn, L * (q + 1) / sn
                        if not (free(t0, 60) and free(t1, 60) and free((t0 + t1) / 2, 60)): continue
                        A, B, C, D = f(t0, y + 1, 8), f(t1, y + 1, 8), f(t1, y + 1, -w[q + 1]), f(t0, y + 1, -w[q]); hh = lambda P_, h: (P_[0], P_[1] + h, P_[2]); A2, B2, C2, D2 = hh(f(t0, y, 0), 22), hh(f(t1, y, 0), 22), hh(f(t1, y, -w[q + 1] * .7), 20), hh(f(t0, y, -w[q] * .7), 20)
                        k.face(deco, 'snow', [B2, A2, D2, C2], WHITE); lo = (.80, .87, .99); k.face(deco, 'snow', [B, A, A2, B2], lo); k.face(deco, 'snow', [D, C, C2, D2], lo)
                    for q in range(m): 
                        t = L * (q + .5) / m
                        if free(t) and all(math.dist(f(t, y, -46), o) > 330 for o in stood): posts.append((f(t, y, -46), True)); stood.append(posts[-1][0]) 
                        else: posts.append(None)
                        g = f(t, 0, -120); h = G.below(g[0], g[2], y - 120); h = WATER - 500 if h is None else max(h, WATER - 500)  # a leg down to the rock
                        if y - 100 - h > 60: k.box(solid, 'planks', g[0] - 42, g[0] + 42, h - 30, y - 98, g[2] - 42, g[2] + 42, (.6, .52, .52), top=False)
                    k.icicles(f(0, y - 100, 2), f(L, y - 100, 2), int(L / 260), 80)
                last = None
                for q, pp in enumerate(posts + posts[:1]):
                    if pp is None: last = None; continue
                    c = np.array(pp[0])
                    if q < len(posts):
                        k.box(deco, 'planks', c[0] - 15, c[0] + 15, y, y + 330, c[2] - 15, c[2] + 15, (.66, .5, .44), bottom=False); k.lantern(c + (0, 368, 0), 30)
                        k.blob(c + (0, 418, 0), 22, (1, 1, 1))
                    if last is not None and math.dist(last, c) < 1300 and all(clear(last + (c - last) * w, y) for w in (.12, .25, .38, .5, .62, .75, .88)): k.garland(last + (0, 325, 0), c + (0, 325, 0), 70)
                    last = c
