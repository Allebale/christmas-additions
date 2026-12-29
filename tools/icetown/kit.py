# Building kit: closed shapes only (walls, plinths, roofs with undersides), decals and snow over them
import numpy as np, math, base64, io, random
import shapely.geometry as sg, shapely.ops as so
import mapbox_earcut as earcut
import textures as TX
CUT = {'trim', 'glow'}; UNLIT = {'glow'}
PX = {'plaster': 900, 'stone': 520, 'shingles': 620, 'planks': 560, 'snow': 700, 'ice': 900, 'water': 2600}
WHITE = (1, 1, 1)
def mix(a, b, t): return tuple(p + (q - p) * t for p, q in zip(a, b))
class Mesh:
    def __init__(s): s.p = {}
    def tri(s, tex, P, N, U, C, I):
        b = s.p.setdefault(tex, dict(P=[], N=[], U=[], C=[], I=[], n=0)); P = np.asarray(P, float); k = len(P)
        b['P'].append(P); b['N'].append(np.broadcast_to(np.asarray(N, float), (k, 3))); b['U'].append(np.asarray(U, float)); b['C'].append(np.broadcast_to(np.asarray(C, float), (k, 3))); b['I'].append(np.asarray(I) + b['n']); b['n'] += k
    def tris(s): return sum(len(np.concatenate(b['I'])) for b in s.p.values())
    def corners(s): return sum(b['n'] for b in s.p.values())
    def soup(s): return np.concatenate([np.concatenate(b['P'])[np.concatenate(b['I'])] for b in s.p.values()])
    def model(s, id_, label, separate=True):
        parts = []; allp = np.concatenate([np.concatenate(b['P']) for b in s.p.values()]); e = lambda a, t: base64.b64encode(np.ascontiguousarray(a).astype(t).tobytes()).decode()
        for tex, b in s.p.items():
            im = TX.ALL['trim' if tex == 'glow' else tex](); f = io.BytesIO(); im.save(f, 'PNG'); C = np.clip(np.concatenate(b['C']), 0, 1) * 255; C = np.concatenate([C, np.full((len(C), 1), 255)], 1).round()
            parts.append(dict(png=base64.b64encode(f.getvalue()).decode(), cutout=tex in CUT, unlit=tex in UNLIT, wrap=[1, 1], position=e(np.concatenate(b['P']), '<f4'), normal=e(np.concatenate(b['N']), '<f4'), uv=e(np.concatenate(b['U']), '<f4'), color=e(C, 'u1'), index=e(np.concatenate(b['I']), '<u4')))
        return dict(id=id_, label=label, triangles=int(s.tris()), size=[int(math.ceil(v)) for v in np.ptp(allp, axis=0)], separate=separate, parts=parts)
# atlas cells (u0, v0, u1, v1), v down
Q = 1 / 256
CELL = dict(arch=(0, 0, 64, 96), square=(64, 0, 128, 96), door=(128, 0, 192, 96), shutter=(192.5, 1, 223, 95), timber=(225, 1, 255, 95), quoin=(0, 96, 32, 160), bandstone=(32, 96, 160, 128), clock=(160, 96, 224, 160),
            awning=(0, 160, 64, 224), blind=(64, 160, 128, 256), white=(132, 164, 188, 252))
CELL = {k: tuple(q * Q for q in v) for k, v in CELL.items()}
class Kit:
    def __init__(s, solid, deco, light=WHITE):
        s.S, s.D = solid, deco; s.pos = np.zeros(3); s.yaw = 0; s.r = random.Random(1); s.light = light; s.hide = None
    def at(s, pos, yaw, seed): s.pos = np.array(pos, float); s.yaw = math.radians(yaw); s.r = random.Random(seed)
    def w(s, P):
        P = np.asarray(P, float); c, n = math.cos(s.yaw), math.sin(s.yaw); return np.stack([P[:, 0] * c + P[:, 2] * n, P[:, 1], -P[:, 0] * n + P[:, 2] * c], 1) + s.pos
    def raw(s, m, tex, P, U, C, I=None, N=None):
        P = np.asarray(P, float); I = [[0, 1, 2], [0, 2, 3]][:len(P) - 2] if I is None else I
        if N is None: N = np.cross(P[1] - P[0], P[2] - P[0]); l = np.linalg.norm(N); N = N / l if l else (0, 1, 0)
        c, n = math.cos(s.yaw), math.sin(s.yaw); N = np.asarray(N, float).reshape(-1, 3); N = np.stack([N[:, 0] * c + N[:, 2] * n, N[:, 1], -N[:, 0] * n + N[:, 2] * c], 1)
        C = np.asarray(C, float) * (s.light if tex != 'glow' else 1); m.tri(tex, s.w(P), N if len(N) == len(P) else N[0], U, C, I)
    def face(s, m, tex, P, C, up=None, origin=None, sc=None):
        # a flat face textured by size; v runs down `up`
        P = np.asarray(P, float); n = np.cross(P[1] - P[0], P[2] - P[0]); l = np.linalg.norm(n)
        if l < 1e-6 and len(P) == 4: n = np.cross(P[2] - P[0], P[3] - P[0]); l = np.linalg.norm(n)
        if l < 1e-6: return
        n = n / l
        up = np.asarray(up if up is not None else ((0, 1, 0) if abs(n[1]) < .9 else (0, 0, -1)), float); up = up - n * (up @ n); up /= np.linalg.norm(up); r = np.cross(up, n)
        k = sc or PX[tex]; o = np.zeros(3) if origin is None else np.asarray(origin, float); s.raw(m, tex, P, np.stack([(P - o) @ r / k, -(P - o) @ up / k], 1), C, N=n)
    def cell(s, m, name, P, C=WHITE, lit=False):  # P: lower left, lower right, upper right, upper left
        u0, v0, u1, v1 = CELL[name]; s.raw(m, 'glow' if lit else 'trim', P, [(u0, v1), (u1, v1), (u1, v0), (u0, v0)], C)
    def shade(s, c, y, y0, y1): t = min(1, max(0, (y - y0) / max(1, y1 - y0))); return tuple(q * (.70 + .30 * t ** .6) for q in c)
    def box(s, m, tex, x0, x1, y0, y1, z0, z1, C, bottom=True, top=True, ao=False, sides=(1, 1, 1, 1), taper=0, sc=None):
        lo = s.shade(C, 0, 0, 1) if ao else C; t = taper
        a = [(x0, y0, z1), (x1, y0, z1), (x1, y0, z0), (x0, y0, z0)]; b = [(x0 + t, y1, z1 - t), (x1 - t, y1, z1 - t), (x1 - t, y1, z0 + t), (x0 + t, y1, z0 + t)]
        for i in range(4):
            if sides[i]: j = (i + 1) % 4; s.face(m, tex, [a[i], a[j], b[j], b[i]], [lo, lo, C, C], sc=sc)
        if top: s.face(m, tex, b, C, sc=sc)
        if bottom: s.face(m, tex, a[::-1], mix(C, (.2, .25, .4), .5), sc=sc)
    # --- walls: side 0 +z, 1 +x, 2 -z, 3 -x; point(side, along, y, out) of a box
    def on(s, R, side, t, y, out):
        x0, x1, z0, z1 = R
        return {0: (x0 + t, y, z1 + out), 1: (x1 + out, y, z1 - t), 2: (x1 - t, y, z0 - out), 3: (x0 - out, y, z0 + t)}[side]
    def width(s, R, side): return R[1] - R[0] if side % 2 == 0 else R[3] - R[2]
    def quoins(s, R, y0, y1, C=(1, 1, 1), h=300, w=104):
        n = max(1, round((y1 - y0) / h)); H = (y1 - y0) / n
        for side in range(4):
            W = s.width(R, side)
            for i in range(n):
                a, b = y0 + i * H, y0 + (i + 1) * H
                s.cell(s.D, 'quoin', [s.on(R, side, 0, a, 5), s.on(R, side, w, a, 5), s.on(R, side, w, b, 5), s.on(R, side, 0, b, 5)], C)
                u0, v0, u1, v1 = CELL['quoin']; P = [s.on(R, side, W - w, a, 5), s.on(R, side, W, a, 5), s.on(R, side, W, b, 5), s.on(R, side, W - w, b, 5)]
                s.raw(s.D, 'trim', P, [(u1, v1), (u0, v1), (u0, v0), (u1, v0)], C)
    def walls(s, R, y0, y1, C, quoin=True, top=True, qc=(1, 1, 1)):
        s.box(s.S, 'plaster', R[0], R[1], y0, y1, R[2], R[3], C, ao=True, top=top, bottom=True)
        if quoin: s.quoins(R, y0, y1, qc)
    def band(s, R, y, h=46, out=16, C=(1.08, 1.08, 1.12), tex='stone', snow=True):
        s.box(s.D, tex, R[0] - out, R[1] + out, y, y + h, R[2] - out, R[3] + out, C)
    def plinth(s, R, y0, y1, C=(.95, .98, 1.08), out=26): s.box(s.S, 'stone', R[0] - out, R[1] + out, y0, y1, R[2] - out, R[3] + out, C, ao=False)
    def snowstrip(s, P0, P1, P2, P3, th=16):  # a small slab of snow on a flat top given its four corners (ccw from above)
        A = np.array([P0, P1, P2, P3], float); B = A + (0, th, 0); c = B.mean(0); B2 = c + (B - c) * (.94, 1, .8)
        s.face(s.D, 'snow', B2, (1, 1, 1))
        for i in range(4): j = (i + 1) % 4; s.face(s.D, 'snow', [A[i], A[j], B2[j], B2[i]], (.82, .88, .98))
    def window(s, R, side, t, y, w=150, kind='arch', shutters=None, sill=True, flower=False):
        h = w * 1.5; a, b = t - w / 2, t + w / 2; o = 9
        if s.hidden(s.on(R, side, t, y + h / 2, 40)): return
        s.cell(s.D, kind, [s.on(R, side, a, y, o), s.on(R, side, b, y, o), s.on(R, side, b, y + h, o), s.on(R, side, a, y + h, o)], lit=True)
        if shutters:
            for k in (0, 1):
                g0, g1 = (a - w * .5, a) if k == 0 else (b, b + w * .5); e = (26, o) if k == 0 else (o, 26); top = y + h * (.94 if kind == 'square' else .72)
                P = [s.on(R, side, g0, y + 8, e[0]), s.on(R, side, g1, y + 8, e[1]), s.on(R, side, g1, top, e[1]), s.on(R, side, g0, top, e[0])]; s.cell(s.D, 'shutter', P, shutters); s.cell(s.D, 'shutter', [P[1], P[0], P[3], P[2]], mix(shutters, (0, 0, 0), .35))
        if sill: s.sill(R, side, a - 16, b + 16, y - 24, 30, 44, flower)
    def sill(s, R, side, a, b, y, h, out, flower):
        # a sill heaped with snow (its top and front one bevel); with flower a green garland hanging from it
        P = lambda t, yy, o: s.on(R, side, t, yy, o); f = [P(a, y, out), P(b, y, out), P(b, y + h, out), P(a, y + h, out)]; t = [P(a + 6, y + h + 26, 0), P(b - 6, y + h + 26, 0)]
        s.face(s.D, 'stone', f, (1.1, 1.1, 1.14)); s.face(s.D, 'snow', [f[3], f[2], t[1], t[0]], WHITE); s.face(s.D, 'snow', [P(b, y, out), P(b, y, 0), t[1], f[2]], (.8, .86, .98)); s.face(s.D, 'snow', [P(a, y, 0), P(a, y, out), f[3], t[0]], (.8, .86, .98))
        if flower:
            m = (a + b) / 2; g = (.14, .40, .22); G = lambda q, yy: P(q, yy, out + 4)
            s.raw(s.D, 'trim', [G(a, y + h), G(a + 8, y - 8), G(m, y - 44), G(b - 8, y - 8), G(b, y + h), G(m, y + 4)], [s.wuv()] * 6, [g, g, (.10, .30, .17), g, g, (.2, .5, .28)], [(0, 1, 5), (1, 2, 5), (2, 3, 5), (3, 4, 5)])
            r = 15; q = [G(m - r * 2, y - 6), G(m - r * 2, y - 34), G(m, y - 20), G(m + r * 2, y - 34), G(m + r * 2, y - 6)]; s.raw(s.D, 'trim', [np.array(v) + (np.array(P(0, 0, 3)) - P(0, 0, 0)) for v in q], [s.wuv()] * 5, (.86, .16, .18), [(0, 1, 2), (2, 3, 4)])
    def wuv(s): u0, v0, u1, v1 = CELL['white']; return ((u0 + u1) / 2, (v0 + v1) / 2)
    def hidden(s, p): return s.hide is not None and s.hide(s.w([p])[0])
    def ledge(s, R, side, a, b, y, h, out, tex, C, snow=True, m=None):
        P = lambda t, yy, o: s.on(R, side, t, yy, o); m = m or s.D
        s.face(m, tex, [P(a, y, out), P(b, y, out), P(b, y + h, out), P(a, y + h, out)], C); s.face(m, tex, [P(b, y, out), P(b, y, 0), P(b, y + h, 0), P(b, y + h, out)], C); s.face(m, tex, [P(a, y, 0), P(a, y, out), P(a, y + h, out), P(a, y + h, 0)], C)
        s.face(m, tex, [P(a, y, 0), P(b, y, 0), P(b, y, out), P(a, y, out)], mix(C, (.2, .25, .4), .5)); s.face(m, tex, [P(a, y + h, out), P(b, y + h, out), P(b, y + h, 0), P(a, y + h, 0)], C)
        if snow: s.snowstrip(P(a, y + h, out), P(b, y + h, out), P(b, y + h, 0), P(a, y + h, 0), 18)
    def blob(s, c, r, C, lit=False):
        c = np.array(c, float); V = np.array([(1, 0, 0), (0, 0, -1), (-1, 0, 0), (0, 0, 1), (0, 1, 0), (0, -1, 0)], float) * r + c; F = [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (1, 0, 5), (2, 1, 5), (3, 2, 5), (0, 3, 5)]
        u0, v0, u1, v1 = CELL['white']; u = ((u0 + u1) / 2, (v0 + v1) / 2); s.raw(s.D, 'glow' if lit else 'trim', V, [u] * 6, C, F, N=(V - c) / r)
    def bulb(s, c, r, C):
        V = np.array([(0, 1, 0), (.94, -.33, 0), (-.47, -.33, -.82), (-.47, -.33, .82)]) * r + c; s.raw(s.D, 'glow', V, [s.wuv()] * 4, C, [(0, 1, 2), (0, 2, 3), (0, 3, 1), (1, 3, 2)], N=(V - c) / r)
    def door(s, R, side, t, y, w=230, awning=None, lamps=True, steps=0):
        h = w * 1.5; a, b = t - w / 2, t + w / 2; P = lambda q, yy, o: s.on(R, side, q, yy, o)
        if s.hidden(P(t, y + h / 2, 40)): return
        s.cell(s.D, 'door', [P(a, y, 10), P(b, y, 10), P(b, y + h, 10), P(a, y + h, 10)]); s.ledge(R, side, a - 20, b + 20, y - 40, 40, 70, 'stone', (1.05, 1.05, 1.1), snow=False, m=s.S)
        if awning: s.awning(R, side, a - 40, b + 40, y + h + 60, awning)
        if lamps:
            for q in (a - 46, b + 46): s.lantern(P(q, y + h * .66, 34), 26, arm=P(q, y + h * .66 + 40, 0))
    def lantern(s, c, r=24, arm=None):
        c = np.array(c, float); s.blob(c, r, (1.0, .86, .5), True); q = r * 1.15; h = c[1] + r * .5; V = [(c[0] - q, h, c[2] + q), (c[0] + q, h, c[2] + q), (c[0] + q, h, c[2] - q), (c[0] - q, h, c[2] - q), (c[0], h + r * 1.1, c[2])]
        for i in range(4): s.face(s.D, 'snow', [V[i], V[(i + 1) % 4], V[4]], (.93, .96, 1))
        s.face(s.D, 'snow', V[3::-1], (.3, .3, .4))
    def awning(s, R, side, a, b, y, C=WHITE, out=150, drop=70):
        P = lambda q, yy, o: s.on(R, side, q, yy, o); T = [P(a, y - drop, out), P(b, y - drop, out), P(b, y, 0), P(a, y, 0)]; n = max(1, round((b - a) / 260))
        for i in range(n):
            f = lambda k, l: np.array(T[l]) + (np.array(T[l ^ 1]) - np.array(T[l])) * k
            p = [f(i / n, 0), f((i + 1) / n, 0), f((i + 1) / n, 3 ^ 0 if False else 0), 0]; lo0, lo1 = f(i / n, 0), f((i + 1) / n, 0); hi0, hi1 = np.array(T[3]) + (np.array(T[2]) - T[3]) * (i / n), np.array(T[3]) + (np.array(T[2]) - T[3]) * ((i + 1) / n)
            s.cell(s.D, 'awning', [lo0, lo1, hi1, hi0], C); s.cell(s.D, 'awning', [lo1, lo0, hi0, hi1], mix(C, (.3, .3, .5), .4)); d = np.array((0, -34, 0)); s.cell(s.D, 'awning', [lo0 + d, lo1 + d, lo1, lo0], C); s.cell(s.D, 'awning', [lo1 + d, lo0 + d, lo0, lo1], mix(C, (.3, .3, .5), .4))
    # --- roofs
    def slope(s, A, B, Cc, Dd, col, cover=.7, seed=0):
        # a roof slope (lower left, lower right, upper right, upper left): shingles, and snow with a ragged lower edge
        A, B, Cc, Dd = (np.array(q, float) for q in (A, B, Cc, Dd)); P = [A, B, Cc, Dd] if np.linalg.norm(Cc - Dd) > 1 else [A, B, Cc]; up = (Cc + Dd) / 2 - (A + B) / 2
        lo = mix(col, (.25, .3, .5), .16); s.face(s.S, 'shingles', P, [lo, lo, col, col][:len(P)] if len(P) == 4 else [lo, lo, col], up=up, origin=A)
        if cover <= 0: return
        W = np.linalg.norm(B - A); n = max(4, round(W / 150)); nn = np.cross(B - A, (Dd if len(P) == 4 else Cc) - A); nn /= np.linalg.norm(nn); th = 24
        ks = [s.r.uniform(-1, 1) for _ in range(n + 1)]; slope_l = max(1, np.linalg.norm(up)); amp = min(.16, 60 / slope_l); f = [np.clip(1 - cover + amp * (.9 * k + (.7 if i % 2 else -.7)), .02, .9) for i, k in enumerate(ks)]
        Lp = lambda u, v: (A + (B - A) * u) * (1 - v) + (Dd + (Cc - Dd) * u) * v
        bot = [Lp(i / n, f[i]) + nn * 3 for i in range(n + 1)]; mid = [Lp(i / n, min(1, f[i] + .05)) + nn * th for i in range(n + 1)]; top = [Lp(i / n, 1) + nn * th * .8 + (0, 6, 0) for i in range(n + 1)]
        for i in range(n):
            s.face(s.D, 'snow', [bot[i], bot[i + 1], mid[i + 1], mid[i]], [(.74, .82, .97)] * 2 + [(.97, .98, 1)] * 2, up=up, origin=A)
            q = [mid[i], mid[i + 1], top[i + 1], top[i]]; q = q if np.linalg.norm(top[i + 1] - top[i]) > 2 else q[:3]; s.face(s.D, 'snow', q, (1, 1, 1), up=up, origin=A)
        for e in (0, n):  # the snow's ends
            q = [Lp(e / n, f[e]), mid[e], top[e], Lp(e / n, 1)]; s.face(s.D, 'snow', q, (.85, .9, 1)); s.face(s.D, 'snow', q[::-1], (.85, .9, 1))
    def icicles(s, a, b, n, L=90):
        a, b = np.array(a, float), np.array(b, float)
        for i in range(n):
            c = a + (b - a) * ((i + s.r.uniform(.1, .9)) / n); l = L * s.r.uniform(.4, 1.25); r = 6 + l * .075; V = [c + (r * math.cos(k * 2.094), 0, -r * math.sin(k * 2.094)) for k in range(3)] + [c - (0, l, 0)]
            u0, v0, u1, v1 = CELL['white']; u = ((u0 + u1) / 2, (v0 + v1) / 2); s.raw(s.D, 'trim', V, [u] * 4, [(.86, .95, 1)] * 3 + [(.6, .82, 1)], [(1, 0, 3), (2, 1, 3), (0, 2, 3)], N=[(math.cos(k * 2.094), .2, -math.sin(k * 2.094)) for k in range(3)] + [(0, -1, 0)])
    def roof(s, R, y, h, col, kind='gable', axis='z', over=60, th=34, cover=.80, ice=True, wall=(1, 1, 1), hip=None):
        # over the walls R from height y: closed all round (slopes, gables, eaves, underside)
        x0, x1, z0, z1 = R[0] - over, R[1] + over, R[2] - over, R[3] + over; cx, cz = (x0 + x1) / 2, (z0 + z1) / 2; yb, ye, yt = y - 6, y + th, y + th + h; k = 0 if kind == 'gable' else (hip if hip is not None else min(x1 - x0, z1 - z0) / 2)
        if axis == 'z': r0, r1 = (cx, yt, z0 + k), (cx, yt, z1 - k)
        else: r0, r1 = (x0 + k, yt, cz), (x1 - k, yt, cz)
        c = [(x0, ye, z1), (x1, ye, z1), (x1, ye, z0), (x0, ye, z0)]; d = [(p[0], yb, p[2]) for p in c]; wood = (.62, .46, .36)
        for i in range(4): j = (i + 1) % 4; s.face(s.S, 'planks', [d[i], d[j], c[j], c[i]], wood)
        s.face(s.S, 'planks', d[::-1], (.4, .34, .36))
        if axis == 'z': S = [(c[1], c[2], r0, r1), (c[3], c[0], r1, r0)]; E = [(c[0], c[1], r1), (c[2], c[3], r0)]
        else: S = [(c[0], c[1], r1, r0), (c[2], c[3], r0, r1)]; E = [(c[1], c[2], r1), (c[3], c[0], r0)]
        for q in S: s.slope(*q, col, cover)
        for q in E:
            if kind == 'hip': s.slope(q[0], q[1], q[2], q[2], col, cover)
            else: s.face(s.S, 'planks', q, wall, up=(1, 0, 0) if axis == 'x' and False else None)
        s.beam(r0, r1, 26, mix(col, (1, 1, 1), .35), cover)
        if ice:
            for i in range(4):
                j = (i + 1) % 4; L = np.linalg.norm(np.array(d[i]) - d[j]); s.icicles(d[i], d[j], int(L / 230), 110)
        return yt
    def beam(s, a, b, r, C, cover):
        a, b = np.array(a, float), np.array(b, float)
        if np.linalg.norm(b - a) < 60: return
        if abs(a[0] - b[0]) < 1: s.box(s.D, 'snow' if cover > 0 else 'planks', a[0] - r, a[0] + r, a[1] - r, a[1] + r * 1.1, min(a[2], b[2]), max(a[2], b[2]), WHITE if cover > 0 else C, taper=0)
        else: s.box(s.D, 'snow' if cover > 0 else 'planks', min(a[0], b[0]), max(a[0], b[0]), a[1] - r, a[1] + r * 1.1, a[2] - r, a[2] + r, WHITE if cover > 0 else C)
    def lathe(s, m, tex, c, prof, sides, C, rot=0, cap=True, snow=None, sc=None, cols=None):
        # rings (radius, y) bottom up round c: closed below and above. sides 4 with rot pi/4: a square tower's roof
        c = np.array(c, float); ang = [rot + 2 * math.pi * i / sides for i in range(sides)]; k = 1 / math.cos(math.pi / sides) if sides == 4 else 1
        ring = lambda r, y: [c + (r * k * math.sin(a), y, r * k * math.cos(a)) for a in ang]; Rr = [ring(r, y) for r, y in prof]; lens = 0
        for q in range(len(prof) - 1):
            C0, C1 = (cols[q], cols[q + 1]) if cols else (C, C); dv = math.hypot(prof[q + 1][0] - prof[q][0], prof[q + 1][1] - prof[q][1]); K = sc or PX.get(tex, 600)
            for i in range(sides):
                j = (i + 1) % sides; P = [Rr[q][i], Rr[q][j], Rr[q + 1][j], Rr[q + 1][i]]; w0 = np.linalg.norm(P[1] - P[0]) / K / 2; w1 = np.linalg.norm(P[2] - P[3]) / K / 2; U = [(-w0 + .5, -lens), (w0 + .5, -lens), (w1 + .5, -(lens + dv / K)), (-w1 + .5, -(lens + dv / K))]
                if tex in ('trim', 'glow'): u0, v0, u1, v1 = CELL['white']; U = [((u0 + u1) / 2, (v0 + v1) / 2)] * 4
                n = np.cross(P[1] - P[0], P[3] - P[0]) if np.linalg.norm(P[1] - P[0]) > 1 else np.cross(P[2] - P[1], P[3] - P[1]); l = np.linalg.norm(n)
                if l < 1e-6: continue
                cc = [C0, C0, C1, C1]
                if np.linalg.norm(P[2] - P[3]) < 1: P, U, cc = P[:3], U[:3], cc[:3]
                elif np.linalg.norm(P[1] - P[0]) < 1: P, U, cc = [P[0], P[2], P[3]], [U[0], U[2], U[3]], [C0, C1, C1]
                s.raw(m, tex, P, U, cc, N=n / l)
            lens += dv / (sc or PX.get(tex, 600))
        for q, up in ((0, False), (len(prof) - 1, True)):
            if cap and prof[q][0] > 1:
                P = Rr[q] if up else Rr[q][::-1]; I = [(0, i, i + 1) for i in range(1, sides - 1)]; U = np.array([(p[0] / 600, p[2] / 600) for p in P]); 
                if tex in ('trim', 'glow'): u0, v0, u1, v1 = CELL['white']; U = [((u0 + u1) / 2, (v0 + v1) / 2)] * sides
                s.raw(m, tex, P, U, cols[q] if cols else C, I, N=(0, 1 if up else -1, 0))
    def peak(s, cx, cz, half, y, h, col, sides=4, over=50, cover=.55, curve=.5, knob=(1, .84, .36), ice=True):
        # a pointed roof, curving up; snow over its top; a knob
        r0 = half + over; rot = math.pi / 4 if sides == 4 else math.pi / sides; prof = [(r0, y - 6), (r0, y + 30)] + [(r0 * (1 - t) ** 1 * (1 - curve * t * (1 - t) * 1.6) + 10 * t, y + 30 + h * t) for t in (.18, .36, .56, .78, 1)]
        g = mix(col, (.2, .25, .45), .25); s.lathe(s.S, 'shingles', (cx, 0, cz), prof, sides, col, rot, cols=[g, g] + [mix(g, col, q) for q in (.4, .7, 1, 1, 1)])
        if cover > 0:
            n = 16 if sides == 4 else sides * 2; 
            for i in range(n):
                pass
            top = prof[2:]; k0 = 1 if cover > .6 else 2; pr = [(top[k0][0] + 6, top[k0][1] - 4)] + [(r + 22, yy + 12) for r, yy in top[k0:-1]] + [(26, y + 30 + h + 8)]
            s.ragged((cx, 0, cz), pr, sides, rot, top[k0 - 1] if k0 else None)
        s.lathe(s.D, 'trim', (cx, 0, cz), [(16, y + 30 + h - 10), (16, y + 30 + h + 40), (34, y + 30 + h + 64), (34, y + 30 + h + 92), (0, y + 30 + h + 130)], 6, knob)
        if ice:
            q = r0 / (1 if sides != 4 else 1); C = [(cx + r0 * (1 / math.cos(math.pi / 4) if sides == 4 else 1) * math.sin(rot + 2 * math.pi * i / sides), y - 6, cz + r0 * (1 / math.cos(math.pi / 4) if sides == 4 else 1) * math.cos(rot + 2 * math.pi * i / sides)) for i in range(sides)]
            for i in range(sides): s.icicles(C[i], C[(i + 1) % sides], max(2, int(2 * r0 / 190)) if sides == 4 else 2)
    def ragged(s, c, pr, sides, rot, below):
        # snow on a pointed roof, its lower edge hanging down in tongues along each side
        k = 1 / math.cos(math.pi / sides) if sides == 4 else 1; c = np.array(c, float); m = 5 if sides == 4 else 2; pt = lambda r, y, i, t: c + (np.array([r * k * math.sin(rot + 2 * math.pi * i / sides), y, r * k * math.cos(rot + 2 * math.pi * i / sides)]) * (1 - t) + np.array([r * k * math.sin(rot + 2 * math.pi * (i + 1) / sides), y, r * k * math.cos(rot + 2 * math.pi * (i + 1) / sides)]) * t)
        for i in range(sides):
            edge = []
            for q in range(m + 1):
                f = (.75 if q % 2 else .15) + s.r.uniform(-.12, .2); f = 0 if q in (0, m) else f; r = pr[0][0] + (below[0] + 6 - pr[0][0]) * f; y = pr[0][1] + (below[1] - pr[0][1]) * f; edge.append(pt(r, y, i, q / m))
            for q in range(m): s.face(s.D, 'snow', [edge[q], edge[q + 1], pt(*pr[1], i, (q + 1) / m), pt(*pr[1], i, q / m)], [(.76, .84, .98)] * 2 + [(1, 1, 1)] * 2)
            for a, b in zip(pr[1:], pr[2:]):
                P = [pt(*a, i, 0), pt(*a, i, 1), pt(*b, i, 1), pt(*b, i, 0)]; s.face(s.D, 'snow', P if b[0] > 1 else P[:3], WHITE)
    def chimney(s, x, z, y0, y1, w=95):
        s.box(s.S, 'stone', x - w / 2, x + w / 2, y0, y1, z - w / 2, z + w / 2, (.92, .8, .8), sc=300); s.box(s.D, 'stone', x - w * .62, x + w * .62, y1 - 40, y1, z - w * .62, z + w * .62, (1, .95, .95), sc=300); s.snowstrip((x - w * .6, y1, z + w * .6), (x + w * .6, y1, z + w * .6), (x + w * .6, y1, z - w * .6), (x - w * .6, y1, z - w * .6), 34)
    # --- extruded outlines (arches): the shape stands in a (along, y) plane
    def extrude(s, m, tex, poly, plane, d0, d1, C, side=None, sc=None):
        # plane 'x': along = x, depth z; 'z': along = -z (seen from +x), depth x
        f = (lambda a, y, d: (a, y, d)) if plane == 'x' else (lambda a, y, d: (d, y, -a)); polys = getattr(poly, 'geoms', [poly]); K = sc or PX[tex]
        for p in polys:
            p = sg.polygon.orient(p, 1); rings = [np.array(p.exterior.coords)[:-1]] + [np.array(h.coords)[:-1] for h in p.interiors]; V = np.concatenate(rings); I = np.array(earcut.triangulate_float64(V, np.cumsum([len(r) for r in rings]))).reshape(-1, 3); a = V[I]; e1, e2 = a[:, 1] - a[:, 0], a[:, 2] - a[:, 0]; ar = e1[:, 0] * e2[:, 1] - e1[:, 1] * e2[:, 0]; I[ar < 0] = I[ar < 0][:, ::-1]; cc = [C] * len(V)
            U = np.stack([V[:, 0] / K, -V[:, 1] / K], 1); n = np.array(f(0, 0, 1), float); s.raw(m, tex, [f(x, y, d1) for x, y in V], U, C, I, N=n); s.raw(m, tex, [f(x, y, d0) for x, y in V], U * (-1, 1), C, I[:, ::-1], N=-n)
            for r in rings:
                for i in range(len(r)): a, b = r[i], r[(i + 1) % len(r)]; s.face(m, tex, [f(*a, d0), f(*b, d0), f(*b, d1), f(*a, d1)], side or C, sc=sc)
    def belfry(s, cx, cz, half, y0, y1, C, pillar=.26, bell=True):
        # four corner pillars joined by arches, a floor and a ceiling, a bell inside
        p = half * 2 * pillar; op = half * 2 - 2 * p; sp = y0 + (y1 - y0) * .5; top = y1 - 40; rr = min(op / 2, top - sp - 20)
        arch = [(op / 2 * math.cos(a), sp + rr * math.sin(a)) for a in np.linspace(0, math.pi, 9)]
        W = sg.Polygon([(-half, y0), (-op / 2, y0)] + arch[::-1] + [(op / 2, y0), (half, y0), (half, y1), (-half, y1)]); t = min(p * .8, 80)
        inner = sg.Polygon([(-half + t, y0), (-op / 2, y0)] + arch[::-1] + [(op / 2, y0), (half - t, y0), (half - t, y1), (-half + t, y1)])
        px, pz = s.pos.copy(), s.yaw
        sh = lambda P, dx: so.transform(lambda x, y: (x + dx, y), P)
        s.extrude(s.S, 'plaster', sh(W, cx), 'x', cz + half - t, cz + half, C); s.extrude(s.S, 'plaster', sh(W, cx), 'x', cz - half, cz - half + t, C)
        s.extrude(s.S, 'plaster', sh(inner, -cz), 'z', cx + half - t, cx + half, C); s.extrude(s.S, 'plaster', sh(inner, -cz), 'z', cx - half, cx - half + t, C)
        R = (cx - half, cx + half, cz - half, cz + half); s.band(R, y0 - 20, 50, 24); s.band(R, y1 - 34, 40, 20)
        s.box(s.S, 'planks', R[0] + 6, R[1] - 6, y0 - 30, y0 + 6, R[2] + 6, R[3] - 6, (.8, .75, .75))
        if bell: b = half * .42; Y = sp + rr * .55; s.lathe(s.D, 'trim', (cx, 0, cz), [(b * 1.05, Y - b * 1.5), (b * .82, Y - b * 1.1), (b * .62, Y - b * .3), (b * .3, Y), (0, Y + 10)], 8, (.95, .72, .26)); s.blob((cx, Y - b * 1.6, cz), b * .22, (.6, .44, .2))
    def garland(s, a, b, sag=60, n=None):
        a, b = np.array(a, float), np.array(b, float); L = np.linalg.norm(b - a); n = n or max(3, int(L / 150)); P = [a + (b - a) * t - (0, sag * 4 * t * (1 - t), 0) for t in np.linspace(0, 1, n + 1)]; cs = [(1, .3, .26), (.36, 1, .45), (1, .85, .35), (.4, .65, 1)]
        d = (b - a) / L; w = np.array((0, 5, 0))
        for i in range(n):
            s.face(s.D, 'planks', [P[i] - w, P[i + 1] - w, P[i + 1] + w, P[i] + w], (.16, .34, .2)); s.face(s.D, 'planks', [P[i + 1] - w, P[i] - w, P[i] + w, P[i + 1] + w], (.16, .34, .2))
            if i: s.bulb(P[i] - (0, 16, 0), 17, cs[i % 4])
