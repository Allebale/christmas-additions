# The Ice Cave town's own pictures (all drawn here), 256 square, laid edge to edge
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
N = 256
def noise(seed, octs=(4, 8, 16, 32, 64), amp=None):
    r = np.random.default_rng(seed); out = np.zeros((N, N))
    for i, o in enumerate(octs):
        g = r.random((o, o)); y = np.arange(N) * o / N; y0 = y.astype(int); f = y - y0; f = f * f * (3 - 2 * f)
        a = g[y0 % o][:, y0 % o]; b = g[y0 % o][:, (y0 + 1) % o]; c = g[(y0 + 1) % o][:, y0 % o]; d = g[(y0 + 1) % o][:, (y0 + 1) % o]
        out += ((a * (1 - f) + b * f) * (1 - f)[:, None] + (c * (1 - f) + d * f) * f[:, None] - .5) * (amp[i] if amp else .5 ** i)
    return out
def img(a): return Image.fromarray(np.clip(a, 0, 255).astype('u1'))
def plaster():
    n = noise(1); m = noise(2, (32, 64, 128), (1, 1, 1)); v = 232 + 26 * n + 9 * m
    return img(np.stack([v, v * .985, v * .955], -1))
def blocks(seed, rows, cols, base, var, mortar, gap=5, round_=6, big=True):
    r = np.random.default_rng(seed); S = 2; im = Image.new('RGB', (N * S, N * S), mortar); d = ImageDraw.Draw(im); h = N * S / rows
    for y in range(rows):
        cuts = np.linspace(0, N * S, cols + 1)[:-1] + (h * .9 if y % 2 else 0) + r.uniform(-h * .14, h * .14, cols)
        for i in range(cols):
            a = cuts[i]; b = cuts[(i + 1) % cols] + (N * S if i == cols - 1 else 0); k = r.uniform(-1, 1); c = [int(np.clip(q + k * var + r.uniform(-5, 5), 0, 255)) for q in base]
            for o in (-N * S, 0, N * S):
                bx = (a + gap + o, y * h + gap, b - gap + o, (y + 1) * h - gap)
                d.rounded_rectangle((bx[0], bx[1] + 3, bx[2], bx[3] + 3), round_ * S, fill=tuple(int(q * .62) for q in c))
                d.rounded_rectangle(bx, round_ * S, fill=tuple(c)); d.line((bx[0] + 12, bx[1] + 3, bx[2] - 12, bx[1] + 3), fill=tuple(min(255, int(q * 1.16)) for q in c), width=4)
    a = np.asarray(im.resize((N, N), Image.LANCZOS), float); return img(a + 16 * noise(seed + 9)[:, :, None] + 8 * noise(seed + 5, (64, 128), (1, 1))[:, :, None])
def stone(): return blocks(3, 4, 3, (156, 164, 178), 16, (92, 100, 118))
def shingles():
    # round-ended wooden shingles, light, coloured by the corners' colours
    S = 2; im = Image.new('RGB', (N * S, N * S), (120, 120, 120)); d = ImageDraw.Draw(im); r = np.random.default_rng(5); rows = 8; w = N * S / 8; h = N * S / rows
    tone = r.uniform(.8, 1.06, (rows, 9))
    for y in range(-1, rows + 1):      # (upper rows over the lower ones' tops: the picture's top is up the roof)
        yy = rows - 1 - y
        for x in range(-1, 9):
            t = tone[yy % rows, x % 8]; x0 = x * w + (w / 2 if yy % 2 else 0); y0 = yy * h
            for k, c in ((0, 96), (3, 235)):
                v = int(np.clip(c * (t if k else 1), 0, 255)); d.rounded_rectangle((x0 + k, y0 - h * .5, x0 + w - k, y0 + h * 1.12 - k), w * .42, fill=(v, v, v))
            d.line((x0 + w * .5, y0 + h * .1, x0 + w * .5, y0 + h * .8), fill=(int(205 * t),) * 3, width=2)
    return img(np.asarray(im.resize((N, N), Image.LANCZOS), float) + 14 * noise(8)[:, :, None])
def planks():
    S = 2; r = np.random.default_rng(6); a = np.zeros((N, N, 3)); n = noise(12, (4, 8), (1, .5)); k = 5
    y = np.arange(N); x = np.arange(N)
    for i in range(k):
        s = slice(int(i * N / k), int((i + 1) * N / k)); g = np.sin((y / N * 2 * np.pi)[None, :] * r.integers(1, 3) + r.uniform(0, 6)) * 3
        row = np.arange(s.start, s.stop)[:, None]; gr = np.sin((row + g) * r.uniform(.7, 1.1)) * 7 + r.uniform(-14, 14); base = np.array([168, 118, 76]) * r.uniform(.88, 1.08)
        a[s] = base + gr[:, :, None]; a[s.start:s.start + 3] *= .42; a[s.start + 3:s.start + 5] *= 1.12
        j = r.integers(20, N - 20); a[s, j:j + 3] *= .45
        for q in (j - 9, j + 12): a[s.start + (s.stop - s.start) // 2 - 2:s.start + (s.stop - s.start) // 2 + 2, q - 2:q + 2] = (70, 66, 70)
    return img(a + 18 * n[:, :, None])
def snow():
    n = noise(21); s = noise(22, (128,), (1,)); v = 240 + 14 * n + 7 * s
    return img(np.stack([v * .965, v * .985, v * 1.03], -1))
def trim():
    # One picture for all small things (see-through where alpha is 0): cells of 64
    S = 4; im = Image.new('RGBA', (N * S, N * S), (0, 0, 0, 0)); d = ImageDraw.Draw(im); U = 64 * S
    def cell(x, y): return x * U, y * U
    # 0,0 and 1,0: arched window lit, square window lit (64 wide, 96 high: rows 0 to 1.5)
    def window(x, arched, glow=((255, 224, 140), (255, 176, 74)), curtain=(206, 62, 58)):
        X, Y = cell(x, 0); W, H = U, U * 3 // 2; f = (118, 78, 50); fl = (164, 114, 74)
        def shape(m, c):
            b = (X + m, Y + m, X + W - m - 1, Y + H - m - 1)
            if arched: d.pieslice((b[0], b[1], b[2], b[1] + (b[2] - b[0])), 180, 360, fill=c); d.rectangle((b[0], b[1] + (b[2] - b[0]) // 2, b[2], b[3]), fill=c)
            else: d.rectangle(b, fill=c)
        shape(0, (196, 186, 178)); shape(12, f); shape(18, fl); mask = Image.new('L', im.size, 0); md = ImageDraw.Draw(mask); m = 34
        b = (X + m, Y + m, X + W - m, Y + H - m)
        if arched: md.pieslice((b[0], b[1], b[2], b[1] + b[2] - b[0]), 180, 360, fill=255); md.rectangle((b[0], b[1] + (b[2] - b[0]) // 2, b[2], b[3]), fill=255)
        else: md.rectangle(b, fill=255)
        g = np.zeros((N * S, N * S, 4), 'u1'); yy = np.linspace(0, 1, H)[:, None]; g[Y:Y + H, X:X + W, 3] = 255
        for c in range(3): g[Y:Y + H, X:X + W, c] = (glow[0][c] * (1 - yy) + glow[1][c] * yy)
        gi = Image.fromarray(g); gd = ImageDraw.Draw(gi)
        for sgn in (0, 1):  # curtains, tied back
            x0 = X + (W if sgn else 0); k = -1 if sgn else 1; gd.polygon([(x0, Y), (x0 + k * W * .5, Y), (x0 + k * W * .24, Y + H * .62), (x0 + k * W * .3, Y + H), (x0, Y + H)], fill=curtain)
            for q in (.1, .2): gd.line((x0 + k * W * q, Y, x0 + k * W * q * 1.0, Y + H), fill=tuple(int(c * .8) for c in curtain), width=4)
        im.paste(gi, (0, 0), mask); dd = ImageDraw.Draw(im)
        dd.rectangle((X + W // 2 - 6, Y + m - 2, X + W // 2 + 6, Y + H - m), fill=fl)
        for q in (.4, .68): dd.rectangle((X + m - 2, Y + H * q - 5, X + W - m, Y + H * q + 5), fill=fl)
        for q in (0, 1):  # frost in the lower corners
            dd.polygon([(X + (m if not q else W - m), Y + H - m), (X + (m + 46 if not q else W - m - 46), Y + H - m), (X + (m if not q else W - m), Y + H - m - 40)], fill=(236, 244, 255))
    window(0, True); window(1, False, curtain=(58, 130, 84))
    # 2,0: a door (64 x 96), planked, arched, iron bands, a wreath
    X, Y = cell(2, 0); W, H = U, U * 3 // 2
    d.pieslice((X, Y, X + W - 1, Y + W - 1), 180, 360, fill=(190, 186, 186)); d.rectangle((X, Y + W // 2, X + W - 1, Y + H - 1), fill=(190, 186, 186)); m = 22
    d.pieslice((X + m, Y + m, X + W - m, Y + W - m), 180, 360, fill=(150, 44, 42)); d.rectangle((X + m, Y + W // 2, X + W - m, Y + H - 1), fill=(150, 44, 42))
    for q in range(1, 6): d.line((X + m + q * (W - 2 * m) / 6, Y + 40, X + m + q * (W - 2 * m) / 6, Y + H), fill=(108, 28, 30), width=5)
    for q in (.42, .84): d.rectangle((X + m, Y + H * q, X + W - m, Y + H * q + 14), fill=(66, 62, 72))
    d.ellipse((X + W * .74, Y + H * .62, X + W * .74 + 18, Y + H * .62 + 18), fill=(240, 200, 90))
    r = np.random.default_rng(3); cx, cy = X + W / 2, Y + H * .3
    for i in range(150):
        a = r.uniform(0, 6.283); R = 46 + r.uniform(-13, 13); q = r.uniform(7, 12); g = int(r.uniform(90, 160)); x, y = cx + np.cos(a) * R, cy + np.sin(a) * R; d.ellipse((x - q, y - q, x + q, y + q), fill=(26, g, 52))
    for i in range(9): a = i * .698; x, y = cx + np.cos(a) * 46, cy + np.sin(a) * 46; d.ellipse((x - 7, y - 7, x + 7, y + 7), fill=(230, 50, 50))
    for k in (-1, 1): d.polygon([(cx, cy + 46), (cx + k * 36, cy + 26), (cx + k * 36, cy + 70)], fill=(236, 196, 72))
    # 3,0: a shutter (32 wide half cell, 96 high), and beside it a timber strip
    X, Y = cell(3, 0); W = U // 2
    d.rectangle((X, Y, X + W - 1, Y + H - 1), fill=(236, 236, 236))
    for q in range(11): d.rectangle((X + 16, Y + 22 + q * 32, X + W - 16, Y + 40 + q * 32), fill=(190, 190, 190)); d.line((X + 16, Y + 41 + q * 32, X + W - 16, Y + 41 + q * 32), fill=(140, 140, 140), width=3)
    d.rectangle((X + W, Y, X + U - 1, Y + H - 1), fill=(150, 106, 70)); 
    for q in range(5): d.line((X + W + 10 + q * 26, Y, X + W + 14 + q * 24, Y + H), fill=(118, 80, 52), width=5)
    # row 1.5 to 2.5: 0 corner stones (a strip, uneven edges, laid up and down: 32 wide 64 high), at 0.5 a band of stones
    Y = U * 3 // 2; r = np.random.default_rng(4)
    for i in range(4):
        w = U // 2 if i % 2 else U * 11 // 32; c = r.integers(-14, 14); y0 = Y + i * U // 4
        d.rectangle((0, y0, w - 1, y0 + U // 4 - 1), fill=(118 + c, 120 + c, 132 + c)); d.rounded_rectangle((3, y0 + 4, w - 5, y0 + U // 4 - 7), 10, fill=(196 + c, 200 + c, 212 + c)); d.line((12, y0 + 8, w - 14, y0 + 8), fill=(226, 230, 240), width=4)
    d.rectangle((U // 2, Y, U * 5 // 2 - 1, Y + U // 2 - 1), fill=(122, 124, 138))
    for i in range(6): c = r.integers(-12, 12); x0 = U // 2 + i * U // 3; d.rounded_rectangle((x0 + 4, Y + 5, x0 + U // 3 - 5, Y + U // 2 - 9), 12, fill=(198 + c, 202 + c, 214 + c)); d.line((x0 + 14, Y + 9, x0 + U // 3 - 14, Y + 9), fill=(228, 232, 242), width=4)
    # a clock (64), at 2.5..3.5, rows 1.5
    X = U * 5 // 2; d.ellipse((X, Y, X + U - 1, Y + U - 1), fill=(196, 150, 60)); d.ellipse((X + 18, Y + 18, X + U - 19, Y + U - 19), fill=(255, 244, 214)); cx, cy = X + U / 2, Y + U / 2
    for i in range(12): a = i * .5236; d.line((cx + np.cos(a) * 80, cy + np.sin(a) * 80, cx + np.cos(a) * 98, cy + np.sin(a) * 98), fill=(70, 52, 44), width=8 if i % 3 == 0 else 5)
    d.line((cx, cy, cx, cy - 74), fill=(54, 40, 36), width=9); d.line((cx, cy, cx - 14, cy - 50), fill=(54, 40, 36), width=12); d.ellipse((cx - 10, cy - 10, cx + 10, cy + 10), fill=(196, 60, 50))
    # row 2.5: a striped awning (64 x 32) at 0; a blind arch of stones (64 x 96 from row 2.5) at 1; plain white at 2
    Y = U * 5 // 2
    for i in range(8): d.rectangle((i * U // 8, Y, (i + 1) * U // 8 - 1, Y + U - 1), fill=(208, 48, 48) if i % 2 else (250, 246, 240))
    X = U; W = U; H = U * 3 // 2
    d.pieslice((X, Y, X + W - 1, Y + W - 1), 180, 360, fill=(188, 194, 208)); d.rectangle((X, Y + W // 2, X + W - 1, Y + H - 1), fill=(188, 194, 208))
    for i in range(9): a = 3.1416 + i * .3927; d.line((X + W / 2 + np.cos(a) * W * .36, Y + W / 2 + np.sin(a) * W * .36, X + W / 2 + np.cos(a) * W * .52, Y + W / 2 + np.sin(a) * W * .52), fill=(120, 126, 144), width=6)
    for i in range(4): d.line((X, Y + W * .5 + i * W * .27, X + W, Y + W * .5 + i * W * .27), fill=(120, 126, 144), width=6)
    m = 36; d.pieslice((X + m, Y + m, X + W - m, Y + W - m), 180, 360, fill=(40, 50, 74)); d.rectangle((X + m, Y + W // 2, X + W - m, Y + H - 1), fill=(40, 50, 74))
    d.rectangle((U * 2, Y, U * 3 - 1, Y + U * 3 // 2 - 1), fill=(255, 255, 255))
    a = im.resize((N, N), Image.LANCZOS); al = np.asarray(a).copy(); al[..., 3] = np.where(al[..., 3] > 127, 255, 0); return Image.fromarray(al)
def water():
    # dark water with a net of soft light on it, the same edge to edge
    r = np.random.default_rng(31); yy, xx = np.mgrid[0:N, 0:N] / N; w = .035 * noise(33, (4, 8)); v = .035 * noise(34, (4, 8)); xx, yy = xx + w, yy + v; P = r.random((34, 2)); d = []
    for px, py in P: dx = abs((xx - px + .5) % 1 - .5); dy = abs((yy - py + .5) % 1 - .5); d.append(np.hypot(dx, dy))
    d = np.sort(np.array(d), 0); e = np.clip(1 - (d[1] - d[0]) / .05, 0, 1) ** 2.2; m = noise(35, (4, 8)); k = 128 + 34 * m + 72 * e * (.55 + m)
    return img(np.stack([k * .62, k * .86, np.minimum(k * 1.08, 255)], -1))
def ice():
    r = np.random.default_rng(41); n = noise(42); S = 2; im = Image.new('L', (N * S, N * S), 0); d = ImageDraw.Draw(im)
    for _ in range(13):  # cracks
        x, y = r.uniform(0, N * S, 2); a = r.uniform(0, 6.28)
        for _ in range(r.integers(5, 11)):
            a += r.uniform(-.7, .7); l = r.uniform(16, 46); x2, y2 = x + np.cos(a) * l, y + np.sin(a) * l
            for ox in (-N * S, 0, N * S):
                for oy in (-N * S, 0, N * S): d.line((x + ox, y + oy, x2 + ox, y2 + oy), fill=150, width=3)
            x, y = x2, y2
    c = np.asarray(im.filter(ImageFilter.GaussianBlur(1.4)).resize((N, N), Image.LANCZOS), float); v = 214 + 34 * n + c * .32; return img(np.stack([v * .90, v * .985, np.minimum(v * 1.06, 255)], -1))
def rock(n=512):
    # frosted cave rock with no mark that shows again and again: broad soft patches, ledges, grain, a little frost
    global N
    old, N = N, n
    try:
        w = 26 * noise(51, (3, 6)); v = 26 * noise(52, (3, 6)); y, x = np.mgrid[0:n, 0:n]; warp = lambda a: a[(y + v).astype(int) % n, (x + w).astype(int) % n]
        big = warp(noise(53, (3, 5, 9, 17), (1, .8, .6, .4))); ridge = 1 - abs(warp(noise(54, (4, 8, 16, 32), (1, .6, .4, .25)))) * 2.6; fine = noise(55, (32, 64, 128, 256), (.7, .7, .6, .5)); gy, gx = np.gradient(big * 40 + ridge * 16 + fine * 5, axis=(0, 1)); lit = np.clip(-(gx * .5 + gy * .85), -2.4, 2.4)
        k = 150 + 34 * big + 13 * lit + 10 * fine + 10 * np.clip(ridge, 0, 1) ** 3; f = np.clip(warp(noise(56, (5, 11, 23, 47), (1, .8, .6, .5))) - .28, 0, 1) * 60
        return img(np.stack([k * .84 + f, k * .95 + f, k * 1.10 + f], -1))
    finally: N = old
ALL = dict(water=water, ice=ice, plaster=plaster, stone=stone, shingles=shingles, planks=planks, snow=snow, trim=trim)
if __name__ == '__main__':
    S = Image.new('RGB', (N * 6, N * 2), (60, 80, 120))
    for i, (k, f) in enumerate(ALL.items()):
        t = f(); S.paste(t, (i * N, 0), t if t.mode == 'RGBA' else None)
    ALL['trim']().resize((N, N)); S.save('/tmp/xm/tex.png')
