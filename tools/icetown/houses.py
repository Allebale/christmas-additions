# The town's nine buildings: the footprints, heights and outlines of the old ones, own shapes and pictures
from kit import *
CREAM, SAND, TERRA, ROSE, ICE = (1.0, .95, .82), (1.0, .90, .74), (.98, .72, .60), (1.0, .82, .74), (.80, .88, 1.0)
ORANGE, OCHRE, GREEN, TEAL = (.90, .46, .27), (.84, .58, .30), (.24, .60, .38), (.26, .60, .60)
SH = [(.22, .48, .36), (.70, .22, .22), (.24, .38, .62)]
def rect(x0, x1, z0, z1): return (x0, x1, z0, z1)
def row(k, R, side, ys, n, w=130, kind='arch', sh=None, flower=False, skip=()):
    W = k.width(R, side)
    for i in range(n):
        if i not in skip: k.window(R, side, W * (i + .5) / n, ys, w, kind, sh, flower=flower)
def stone_y(dn): return -dn
def brown(k, dn, storeys=1, var=0, door=True):
    # a long house of two floors: the ground floor darker, a big door in the middle of the front (+x)
    R = rect(-490, 490, -1475, 1475); H = 1080; c = [CREAM, SAND, ROSE][var % 3]; g = [TERRA, (.86, .60, .46), (.78, .56, .52)][var % 3]; roof = [ORANGE, (.80, .40, .28), (.86, .54, .30)][var % 3]; sh = SH[var % 3]; y = 0
    k.plinth(R, -dn, 70)
    for f in range(storeys):
        k.walls(R, y, y + 500, g, top=False); k.band(R, y + 490); k.walls(R, y + 500, y + H, c, top=False)
        for sd in (1, 3):
            if sd == 1 and f == 0 and door:
                k.door(R, 1, 1475, 72, 250, awning=WHITE); 
                for t in (450, 850, 2100, 2500): k.window(R, 1, t, 170, 140, 'square', None, flower=True)
            else: row(k, R, sd, y + 150, 6, 120, 'arch')
            row(k, R, sd, y + 700, 5, 140, 'square', sh, flower=sd == 1)
        for sd in (0, 2): row(k, R, sd, y + 150, 2, 130); row(k, R, sd, y + 700, 2, 140, 'square', sh)
        y += H
        if f < storeys - 1: k.band(R, y - 24)
    yt = k.roof(R, y, 270, roof, 'gable', 'z', 70, wall=mix(c, (.8, .7, .6), .4), cover=.80); k.chimney(-210, 700 * (1 if var % 2 else -1), y + 40, yt + 160); k.band(R, y - 40, 34, 10, tex='planks', C=(.7, .5, .4))
    return R
def bricktower(k, dn, var=0):
    cx, cz = 75, -235; R = rect(cx - 485, cx + 485, cz - 485, cz + 485); r = rect(cx - 375, cx + 375, cz - 375, cz + 375)
    k.plinth(R, -dn, 80); k.walls(R, 0, 500, TERRA, top=False); k.band(R, 480); k.walls(R, 500, 2000, CREAM); k.band(R, 1020, 40, 12); k.band(R, 1975, 60, 34); k.walls(r, 2000, 2540, CREAM, top=False)
    for sd in range(4):
        W = k.width(R, sd)
        if sd == 1: k.door(R, 1, W / 2, 82, 230)
        else: k.window(R, sd, W / 2, 150, 150, 'arch')
        k.window(R, sd, W * .28, 660, 130, 'square', SH[0]); k.window(R, sd, W * .72, 660, 130, 'square', SH[0]); k.window(R, sd, W / 2, 1220, 190, 'arch', SH[1], flower=True); k.window(R, sd, W * .5, 1660, 120, 'square'); k.window(r, sd, 375, 2130, 180, 'arch', SH[0])
        q = [(R[0] - 34, R[3] + 34), (R[1] + 34, R[3] + 34), (R[1] + 34, R[2] - 34), (R[0] - 34, R[2] - 34)]
        if True:  # snow on the ledge round the top room
            a, b = q[sd], q[(sd + 1) % 4]; i = [(r[0], r[3]), (r[1], r[3]), (r[1], r[2]), (r[0], r[2])]; c, d = i[(sd + 1) % 4], i[sd]
            k.snowstrip((a[0], 2035, a[1]), (b[0], 2035, b[1]), (c[0], 2035, c[1]), (d[0], 2035, d[1]), 24)
    k.peak(cx, cz, 375, 2540, 400, GREEN)
    return R
def greentower(k, dn, var=0):
    R = rect(-350, 350, -350, 350); k.plinth(R, -dn, 80); k.walls(R, 0, 1400, CREAM if var % 2 == 0 else ROSE, top=False); k.band(R, 640, 60, 18); k.band(R, 1350, 40, 14, tex='planks', C=(.7, .5, .4))
    for sd in range(4):
        if sd == var % 4: k.door(R, sd, 350, 82, 220)
        else: k.window(R, sd, 350, 200, 160, 'arch', SH[1])
        k.window(R, sd, 350, 860, 190, 'square', SH[0], flower=True)
    k.peak(0, 0, 350, 1400, 480, GREEN, over=60); return R
def harbor(k, dn, var=0):
    cx, cz = 0, 80; R = rect(-500, 500, cz - 500, cz + 500); r = rect(-385, 385, cz - 385, cz + 385); b = 345
    k.plinth(R, -dn, 80); k.walls(R, 0, 1500, TERRA); k.band(R, 480); k.band(R, 990, 40, 12); k.band(R, 1470, 66, 34); k.walls(r, 1500, 3060, ROSE); k.band(r, 2230, 50, 16)
    for sd in range(4):
        if sd == 1: k.door(R, 1, 500, 82, 240)
        else: k.window(R, sd, 500, 140, 150, 'arch')
        row(k, R, sd, 620, 2, 140, 'square', SH[2]); row(k, R, sd, 1120, 2, 140, 'square', SH[2]); k.window(r, sd, 385, 1720, 170, 'arch', None, flower=True); c = 160; P = lambda t, y: k.on(r, sd, t, y, 12); k.window(r, sd, 385, 2350, 140, 'arch')
        k.cell(k.D, 'clock', [P(385 - c, 2640), P(385 + c, 2640), P(385 + c, 2960), P(385 - c, 2960)], lit=True)
        q = [(R[0] - 34, R[3] + 34), (R[1] + 34, R[3] + 34), (R[1] + 34, R[2] - 34), (R[0] - 34, R[2] - 34)]; i = [(r[0], r[3]), (r[1], r[3]), (r[1], r[2]), (r[0], r[2])]; a, bb, c2, d = q[sd], q[(sd + 1) % 4], i[(sd + 1) % 4], i[sd]
        k.snowstrip((a[0], 1536, a[1]), (bb[0], 1536, bb[1]), (c2[0], 1536, c2[1]), (d[0], 1536, d[1]), 24)
    k.belfry(cx, cz, b, 3060, 3800, ROSE); k.peak(cx, cz, b, 3800, 640, ORANGE, curve=.35); return R
def plaza(k, dn, var=0):
    # shop: a long low house, a raised middle (its roof top at 1589: a weathervane stands on it), a bell tower at the end
    R = rect(-480, 480, -1590, 850); M = rect(-420, 420, -600, 400); T = rect(-400, 400, 830, 1470); t = 260; cz = 1150
    k.plinth(rect(-480, 480, -1590, 1470), -dn, 70); k.walls(R, 0, 1060, CREAM, top=False); k.band(R, 500, 40, 12); k.walls(T, 0, 1900, SAND); k.band(T, 1060, 44, 14); k.band(T, 1875, 56, 32)
    for sd in (1, 3):
        n = -1; k.door(R, sd, 1220, 72, 250, awning=WHITE)
        for q in (300, 700, 1740, 2140): k.window(R, sd, q, 170, 150, 'arch', None, flower=True)
        for q in (300, 860, 1580, 2140): k.window(R, sd, q, 660, 150, 'square', SH[0])
        k.window(T, sd, 320, 150, 150, 'arch'); k.window(T, sd, 320, 660, 150, 'square', SH[1]); row(k, T, sd, 1300, 2, 150, 'arch')
    row(k, R, 2, 170, 2, 150); row(k, R, 2, 660, 2, 150, 'square', SH[0]); k.door(T, 0, 400, 72, 230); row(k, T, 0, 660, 2, 150, 'square', SH[1]); 
    for sd in (0, 2): row(k, T, sd, 1300, 2, 150, 'arch')
    k.roof(R, 1060, 150, OCHRE, 'hip', 'z', 60, hip=300); k.walls(M, 1060, 1400, SAND, top=False); 
    for sd in (1, 3): row(k, M, sd, 1240, 3, 90, 'square')
    k.roof(M, 1400, 129, OCHRE, 'hip', 'z', 60, hip=380)
    a = [(T[0] - 32, T[3] + 32), (T[1] + 32, T[3] + 32), (T[1] + 32, T[2] - 32), (T[0] - 32, T[2] - 32)]; i = [(-t, cz + t), (t, cz + t), (t, cz - t), (-t, cz - t)]
    for s in range(4): j = (s + 1) % 4; k.snowstrip(*[(p[0], 1931, p[1]) for p in (a[s], a[j], i[j], i[s])], 24)
    k.belfry(0, cz, t, 1920, 2560, SAND); k.peak(0, cz, t, 2560, 360, OCHRE, curve=.3); k.chimney(-250, -1100, 1080, 1420); return R
def boathouse(k, dn, var=0):
    # a row of houses on a quay 1000 over the water, a broad arch through it (a bell hangs under it), a tower over the arch
    X = 490; W1 = rect(-X, X, 1550, 2580); W2 = rect(-X, X, 150, 1550); AR = rect(-X, X, -1830, 150); W3 = rect(-X, X, -2860, -1830)
    k.box(k.S, 'stone', -X - 40, X + 40, -dn, 1000, 150, 2640, (.9, .95, 1.05)); k.box(k.S, 'stone', -X - 40, X + 40, -dn, 1000, -2920, -1830, (.9, .95, 1.05))
    for R, h, c in ((W1, 1900, CREAM), (W2, 2080, SAND), (W3, 2080, CREAM)):
        k.walls(R, 1000, h, c, top=False); k.band(R, 1500, 40, 12)
    a0, a1, sp, ap = -120, 1800, 1000, 1560  # along = -z
    arc = [((a0 + a1) / 2 + (a1 - a0) / 2 * math.cos(q), 1180 + (ap - 1180) * math.sin(q)) for q in np.linspace(0, math.pi, 17)]
    P = sg.Polygon([(-150, -dn), (a0, -dn)] + arc[::-1] + [(a1, -dn), (1830, -dn), (1830, 2180), (-150, 2180)]); k.extrude(k.S, 'plaster', P, 'z', -X, X, CREAM, side=(.72, .74, .86))
    ring = sg.Polygon([(q[0], q[1]) for q in arc] + [((a0 + a1) / 2 + ((a1 - a0) / 2 + 90) * math.cos(q), 1180 + (ap - 1180 + 90) * math.sin(q)) for q in np.linspace(math.pi, 0, 17)]).buffer(0)
    k.extrude(k.D, 'stone', ring, 'z', X, X + 16, (1.05, 1.05, 1.12)); k.extrude(k.D, 'stone', ring, 'z', -X - 16, -X, (1.05, 1.05, 1.12))
    for sd in (1, 3):
        row(k, AR, sd, 1840, 5, 130, 'arch', None, flower=True); row(k, W2, sd, 1130, 3, 150, 'arch', None, flower=True, skip=(1,)); k.door(W2, sd, 700, 1002, 230); row(k, W2, sd, 1660, 4, 140, 'square', SH[0]); row(k, W1, sd, 1130, 3, 140, 'arch'); row(k, W1, sd, 1610, 3, 120, 'square', SH[1]); row(k, W3, sd, 1130, 3, 150, 'arch', None, flower=True); row(k, W3, sd, 1660, 3, 140, 'square', SH[2])
    k.door(W1, 0, 490, 1002, 240, awning=WHITE); row(k, W1, 0, 1610, 3, 120, 'square', SH[1]); row(k, W3, 2, 1130, 3, 140, 'arch'); row(k, W3, 2, 1660, 3, 140, 'square', SH[2])
    k.roof(W1, 1900, 160, OCHRE, 'hip', 'z', 50, hip=350); k.roof(W2, 2080, 170, OCHRE, 'hip', 'z', 50, hip=350); k.roof(W3, 2080, 170, OCHRE, 'hip', 'z', 50, hip=350); k.roof(AR, 2180, 170, OCHRE, 'hip', 'z', 60, hip=350); k.chimney(-180, 870, 2100, 2480); k.chimney(200, -2400, 2100, 2470)
    T = rect(-480, 480, -1410, -290); c = -850; t = 290; k.walls(T, 2180, 3400, CREAM); k.band(T, 2820, 44, 14); k.band(T, 3375, 60, 40)
    for sd in range(4):
        n = 2; row(k, T, sd, 2960, n, 200, 'arch', SH[1], flower=True); row(k, T, sd, 2540, 3, 110, 'square')
    a = [(T[0] - 40, T[3] + 40), (T[1] + 40, T[3] + 40), (T[1] + 40, T[2] - 40), (T[0] - 40, T[2] - 40)]; i = [(-t, c + t), (t, c + t), (t, c - t), (-t, c - t)]
    for s in range(4): j = (s + 1) % 4; k.snowstrip(*[(p[0], 3435, p[1]) for p in (a[s], a[j], i[j], i[s])], 26)
    k.belfry(0, c, t, 3420, 4060, SAND); k.peak(0, c, t, 4060, 330, OCHRE, curve=.2); return rect(-X, X, -2860, 2580)
def hall(k, dn, var=0):
    # a town hall: two wings and an eight sided middle under a dome
    A = rect(-3300, -780, -520, 420); B = rect(1180, 3250, -520, 420); cx, cz = 200, -30; k.box(k.S, 'stone', -3440, 3390, -dn, 400, -660, 1000, (.92, .96, 1.05)); k.snowstrip((-3440, 400, 1000), (3390, 400, 1000), (3390, 400, 430), (-3440, 400, 430), 14)
    for q, R in enumerate((A, B)):
        k.walls(R, 400, 940, TERRA, top=False); k.band(R, 920, 44, 14); k.walls(R, 940, 1480, CREAM, top=False)
        for sd in (0, 2): row(k, R, sd, 530, 5, 160, 'arch', None, flower=sd == 0); row(k, R, sd, 1080, 5, 160, 'square', SH[0])
        sd = 3 if q == 0 else 1; row(k, R, sd, 530, 2, 160); row(k, R, sd, 1080, 2, 160, 'square', SH[0]); k.roof(R, 1480, 260, ORANGE, 'hip', 'x', 70, hip=430); k.chimney((R[0] + R[1]) / 2 + 500, -200, 1560, 1960)
    rot = math.pi / 8; f = 1 / math.cos(math.pi / 8); k.lathe(k.S, 'plaster', (cx, 0, cz), [(1000 * f, 380), (1000 * f, 1260)], 8, CREAM, rot, cap=False); k.lathe(k.S, 'planks', (cx, 0, cz), [(1070 * f, 1250), (1070 * f, 1290), (760 * f, 1400)], 8, ORANGE, rot, cap=True)
    k.lathe(k.S, 'plaster', (cx, 0, cz), [(720 * f, 1380), (720 * f, 1760)], 8, SAND, rot, cap=False); k.lathe(k.D, 'stone', (cx, 0, cz), [(1016 * f, 900), (1016 * f, 946)], 8, (1.08, 1.08, 1.12), rot); k.lathe(k.D, 'snow', (cx, 0, cz), [(1040 * f, 1296), (1000 * f, 1326), (730 * f, 1420)], 8, WHITE, rot, cap=False)
    prof = [(800 * f, 1750), (800 * f, 1800)] + [(790 * f * math.cos(q), 1800 + 420 * math.sin(q)) for q in (.3, .62, .95, 1.25)] + [(60, 2222)]; k.lathe(k.S, 'shingles', (cx, 0, cz), prof, 8, ORANGE, rot); top = [(r + 24, y + 14) for r, y in prof[3:]]; k.lathe(k.D, 'snow', (cx, 0, cz), [(prof[3][0] + 12, prof[3][1] - 30)] + top, 8, WHITE, rot); k.lathe(k.D, 'trim', (cx, 0, cz), [(24, 2220), (24, 2300), (56, 2330), (56, 2370), (0, 2430)], 6, (1, .84, .36))
    ap = 1000  # windows on the eight sides: each side a turned square's side
    P0, Y0 = k.pos.copy(), k.yaw
    for i in range(8):
        a = i * math.pi / 4; c = k.w([(cx, 0, cz)])[0]; k.pos = c; k.yaw = Y0 + a; R8 = rect(-414, 414, -1000, 1000); r8 = rect(-298, 298, -720, 720)
        if i == 0: k.door(R8, 0, 414, 402, 330, awning=None); k.window(r8, 0, 298, 1480, 160, 'arch')
        elif i in (2, 6): k.window(r8, 0, 298, 1480, 160, 'arch')
        else: k.window(R8, 0, 230, 520, 170, 'arch', None, flower=True); k.window(R8, 0, 598, 520, 170, 'arch', None, flower=True); k.window(r8, 0, 298, 1480, 160, 'arch'); k.window(R8, 0, 414, 1010, 130, 'square')
        if i == 0: Q = lambda t, y: k.on(r8, 0, t, y, 60); 
        k.pos, k.yaw = P0.copy(), Y0
    return rect(-3300, 3250, -660, 1000)
def spire(k, dn, var=0):
    R = rect(-1000, 1000, -560, 450); cx, cz = -480, -55; k.box(k.S, 'stone', -1060, 1060, -dn, 300, -620, 510, (.92, .96, 1.05)); k.walls(R, 300, 1290, CREAM, top=False); k.band(R, 770, 44, 14)
    for sd in (0, 2): row(k, R, sd, 400, 5, 150, 'arch', None, flower=True, skip=(2,)); k.door(R, sd, 1000, 302, 240, awning=WHITE); row(k, R, sd, 900, 5, 150, 'square', SH[2])
    for sd in (1, 3): row(k, R, sd, 400, 2, 150, 'arch'); row(k, R, sd, 900, 2, 150, 'square', SH[2])
    k.roof(R, 1290, 190, TEAL, 'hip', 'x', 60, hip=420); h = 400; k.box(k.S, 'plaster', cx - h - 30, cx + h + 30, 1280, 1620, cz - h - 30, cz + h + 30, SAND); T = rect(cx - h - 30, cx + h + 30, cz - h - 30, cz + h + 30); k.band(T, 1600, 60, 30)
    # the timber tower: a core, posts and crossed braces
    k.box(k.S, 'planks', cx - 330, cx + 330, 1620, 3380, cz - 330, cz + 330, (.50, .42, .46)); wood = (.86, .62, .46)
    for a in (-1, 1):
        for b in (-1, 1): k.box(k.S, 'planks', cx + a * 360 - 45, cx + a * 360 + 45, 1620, 3380, cz + b * 360 - 45, cz + b * 360 + 45, wood)
    C = rect(cx - 330, cx + 330, cz - 330, cz + 330)
    for sd in range(4):
        for f in range(4):
            y0, y1 = 1660 + f * 430, 1660 + (f + 1) * 430; P = lambda t, y, o: k.on(C, sd, t, y, o)
            k.ledge(C, sd, 0, 660, y1 - 44, 40, 56, 'planks', wood)
            for m, (p, q) in enumerate((((40, y0), (620, y1 - 44)), ((40, y1 - 44), (620, y0)))):
                d = np.array(q, float) - p; n = np.array([-d[1], d[0]]) / np.linalg.norm(d) * 24; o = 30 + 8 * m
                k.face(k.D, 'planks', [P(p[0] - n[0], p[1] - n[1], o), P(q[0] - n[0], q[1] - n[1], o), P(q[0] + n[0], q[1] + n[1], o), P(p[0] + n[0], p[1] + n[1], o)], wood)
            if f in (0, 2): k.window(C, sd, 330, y0 + 90, 120, 'arch', sill=False)
    k.band(C, 3360, 70, 110); a = [(C[0] - 110, C[3] + 110), (C[1] + 110, C[3] + 110), (C[1] + 110, C[2] - 110), (C[0] - 110, C[2] - 110)]; t = 300; i = [(cx - t, cz + t), (cx + t, cz + t), (cx + t, cz - t), (cx - t, cz - t)]
    for s in range(4): j = (s + 1) % 4; k.snowstrip(*[(p[0], 3430, p[1]) for p in (a[s], a[j], i[j], i[s])], 26); 
    k.belfry(cx, cz, t, 3410, 4130, CREAM); k.peak(cx, cz, t, 4130, 860, TEAL, curve=.45); return R
def gate(k, dn, var=0):
    # a tall gate of ice blocks with a round window over the way through, a gold rim and a gold star in the window
    o = [(-1420, -dn), (1420, -dn), (1330, 1400), (1120, 4900), (760, 5150), (0, 5260), (-760, 5150), (-1120, 4900), (-1330, 1400)]; D = 500; out = sg.Polygon(o); ci = sg.Point(0, 4330).buffer(560, 8); door = sg.Polygon([(-500, -dn - 10), (500, -dn - 10), (500, 3150)] + [(500 * math.cos(q), 3150 + 420 * math.sin(q)) for q in np.linspace(0, math.pi, 13)[1:-1]] + [(-500, 3150)])
    body = out.difference(ci).difference(door); k.extrude(k.S, 'stone', body, 'x', -D, D, (.82, .97, 1.22), side=(.70, .86, 1.12), sc=760)
    rim = lambda p, w: p.buffer(w, join_style=1).difference(p)
    for d0, d1 in ((D, D + 34), (-D - 34, -D)):
        k.extrude(k.D, 'trimgold' if False else 'planks', rim(ci, 70), 'x', d0, d1, (1.5, 1.15, .42)); k.extrude(k.D, 'planks', rim(door, 80).intersection(sg.box(-600, -dn, 600, 3700)), 'x', d0, d1, (1.5, 1.15, .42))
        edge = out.difference(out.buffer(-110, join_style=2)).intersection(sg.box(-1500, 1300, 1500, 5400)); k.extrude(k.D, 'planks', edge, 'x', d0, d1, (1.5, 1.15, .42))
    R0, r0 = 400, 170; S = [(0 + (R0 if i % 2 == 0 else r0) * math.sin(i * math.pi / 5), 4330 + (R0 if i % 2 == 0 else r0) * math.cos(i * math.pi / 5)) for i in range(10)]; u0, v0, u1, v1 = CELL['white']; u = ((u0 + u1) / 2, (v0 + v1) / 2)
    for i in range(10):
        a, b = S[i], S[(i + 1) % 10]; g = [(1, .80, .28), (.95, .62, .16)][i % 2]; k.raw(k.D, 'glow', [(*b, 0), (*a, 0), (0, 4330, 110)], [u] * 3, [g, g, (1, .95, .6)]); k.raw(k.D, 'glow', [(*a, 0), (*b, 0), (0, 4330, -110)], [u] * 3, [g, g, (1, .95, .6)])
    for a, b in ((S[0], (0, 4890)), (S[4], (S[4][0] * 1.4, 4330 + (S[4][1] - 4330) * 1.4)), (S[6], (S[6][0] * 1.4, 4330 + (S[6][1] - 4330) * 1.4))):
        k.box(k.D, 'planks', a[0] - 10, a[0] + 10, min(a[1], b[1]), max(a[1], b[1]), -10, 10, (.9, .7, .3)) if abs(a[0] - b[0]) < 1 else None
    t = o[3:8]
    for i in range(4):  # snow over its top
        p, q = t[i], t[i + 1]; A = [(q[0], q[1], D + 20), (p[0], p[1], D + 20), (p[0], p[1], -D - 20), (q[0], q[1], -D - 20)]; B = [(x, y + 40, z * .97) for x, y, z in A]; k.face(k.D, 'snow', B, WHITE)
        for m in (0, 1, 2, 3): n = (m + 1) % 4; k.face(k.D, 'snow', [A[m], A[n], B[n], B[m]], (.82, .88, .98))
    for z in (D, -D): k.icicles((-480, 3200, z * .9), (480, 3200, z * .9), 0); k.icicles((-1100, 4890, z + (24 if z > 0 else -24)), (1100, 4890, z + (24 if z > 0 else -24)), 14, 160)
    for sx in (-1, 1): 
        for z in (D + 60, -D - 60): k.lantern((sx * 700, 2350, z), 46, arm=1)
    k.garland((-1000, 3000, D + 60), (-520, 2700, D + 60), 80); k.garland((520, 2700, D + 60), (1000, 3000, D + 60), 80); return rect(-1420, 1420, -500, 500)
KIND = {'Boathouse row': boathouse, 'Brick tower': bricktower, 'Plaza shop': plaza, 'Harbor tower': harbor, 'Brown-roofed house': brown, 'Green-roofed tower': greentower, 'Shine Gate': gate, 'Bell tower hall': hall, 'Spire tower': spire}
