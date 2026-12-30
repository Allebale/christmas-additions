"""The HUD's text as tests/languages_test.cpp wrote them: python3 tools/lang/preview.py OUT [code ...]
(the game's own font shown as another, by its width; the language's own letters as the mod draws them)."""
import os
import sys

from PIL import Image, ImageDraw, ImageFont

S = 2
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
col = lambda c: tuple(int(c) >> k & 255 for k in (24, 16, 8, 0))
for code in sys.argv[2:] or ['en', 'fi', 'uk', 'ru', 'ko', 'hi', 'ar', 'ja', 'zh', 'el', 'fa', 'tr', 'cs', 'vi', 'th', 'id', 'is', 'sv']:
    atlas = Image.open('mod/letters/%s.png' % code).split()[3] if os.path.exists('mod/letters/%s.png' % code) else None
    for page in range(1):
        im = Image.new('RGBA', (853 * S, 480 * S), (30, 60, 90, 255))
        for l in open('/tmp/ca-%s.txt' % code, encoding='utf-8'):
            p = l.rstrip('\n').split(' ')
            top = Image.new('RGBA', im.size, 0) if p[0] in 'ROC' else None
            d = ImageDraw.Draw(top or im)
            if p[0] in 'RO':
                x, y, w, h = (float(v) * S for v in p[1:5])
                d.rectangle((x, y, max(x, x + w), max(y, y + h)), **({'fill': col(p[5])} if p[0] == 'R' else {'outline': col(p[5]), 'width': S}))
            elif p[0] == 'C':
                x, y, r = (float(v) * S for v in p[1:4])
                d.ellipse((x - r, y - r, x + r, y + r), fill=col(p[4]))
            elif p[0] == 'G':
                x, y, w, h, u0, v0, u1, v1 = map(float, p[1:9])
                part = atlas.crop((round(u0 * atlas.width), round(v0 * atlas.height), round(u1 * atlas.width), round(v1 * atlas.height)))
                part = part.resize((max(1, round(w * S)), max(1, round(h * S))), Image.LANCZOS)
                c = col(p[9])
                im.paste(Image.new('RGBA', part.size, c[:3] + (255,)), (round(x * S), round(y * S)), part.point(lambda v: v * c[3] // 255))
            elif p[0] == 'T':
                x, y, s = float(p[1]) * S, float(p[2]) * S, float(p[3]) * S
                t, f = ' '.join(p[6:]), int(p[5])
                w = len(t.encode()) * s * 0.56
                x -= w / 2 if f & 4 else w if f & 8 else 0
                d.text((x, y - s * 0.15), t, font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', round(s * 0.8)), fill=col(p[4]))
            if top:
                im.alpha_composite(top)
        im.convert('RGB').save('%s/%s.png' % (out, code))
