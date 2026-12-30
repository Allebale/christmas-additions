"""The letters the game's font for mods lacks (Ukrainian, Russian, Korean, Hindi, Arabic, Japanese, Chinese, Greek, Persian, Turkish, Czech,
Vietnamese, Thai, Icelandic): each language's own, from the
free fonts in fonts/ (OFL), into one picture (mod/letters/<code>.png, white on nothing) and a table (src/letter_tables.h,
drawn by src/letters.h). Hindi, Arabic, Persian and Thai letters join, change shape or stand over each other: their words are shaped here (HarfBuzz) and
written as private characters, U+E000 on, one a shaped letter, an Arabic word's from left to right as it is drawn.
Japanese has no spaces: U+200B between its phrases (budoux), where a line may be broken; Chinese the same, between its words (jieba), and Thai (pythainlp).
make.py calls it. Needs uharfbuzz, freetype-py, budoux, jieba, pythainlp and Pillow."""
import os
import re

import freetype
import uharfbuzz as hb
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = {'uk': 'nunito-800', 'ru': 'nunito-800', 'ko': 'nanum-gothic-800', 'hi': 'noto-sans-devanagari-700', 'ar': 'cairo-700', 'ja': 'mplus-rounded-1c-800', 'zh': 'noto-sans-sc-700',
        'el': 'mplus-rounded-1c-greek-800', 'fa': 'cairo-700', 'tr': 'nunito-latin-800', 'cs': 'nunito-latin-800', 'vi': 'nunito-latin-800', 'is': 'nunito-latin-800', 'th': 'mitr-600'}
LATIN = ('tr', 'cs', 'vi', 'is')      # their lines drawn whole in these letters
# (the whole alphabet, for a custom level's name)
ALPHABET = {'is': 'ÁÐÉÍÓÚÝÞÆÖáðéíóúýþæö', 'tr': 'ÇĞİÖŞÜÂÎÛçğıöşüâîû', 'cs': 'ÁČĎÉĚÍŇÓŘŠŤÚŮÝŽáčďéěíňóřšťúůýž',
            'uk': 'АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯабвгґдеєжзиіїйклмнопрстуфхцчшщьюя',
            'ru': 'АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯабвгдеёжзийклмнопрстуфхцчшщъыьэюя',
            'el': 'ΑΒΓΔΕΖΗΘΙΚΛΜΝΞΟΠΡΣΤΥΦΧΨΩΆΈΉΊΌΎΏαβγδεζηθικλμνξοπρςστυφχψωάέήίόύώϊϋΐΰ'}
SHAPED = {'hi': '[\u0900-\u097f\u200c\u200d]', 'ar': '[\u0600-\u06ff]', 'fa': '[\u0600-\u06ff\u200c]', 'th': '[\u0e00-\u0e7f]'}
BREAK = '\u200b'
MARKS = '、。，．・：！？…「」『』（）“”'   # Japanese and Chinese marks: as wide as their ink, not a whole letter
EM = 44        # the letters' size in the picture
PAD = 3
# how the letters sit in the game's text: its capitals are 7 of the line's 12 high, their foot 8 down
SCALE = {'uk': 10.2, 'ru': 10.2, 'ko': 10.4, 'hi': 10.6, 'ar': 11.0, 'ja': 10.4, 'zh': 10.4, 'el': 10.0, 'fa': 11.0, 'tr': 10.2, 'cs': 10.2, 'is': 10.2, 'vi': 10.0, 'th': 9.6}   # font units an em, of the line's 12
BASE = {'uk': 8.4, 'ru': 8.4, 'ko': 8.6, 'hi': 8.8, 'ar': 8.0, 'ja': 8.6, 'zh': 8.6, 'el': 8.4, 'fa': 8.0, 'tr': 8.4, 'cs': 8.4, 'is': 8.4, 'vi': 8.8, 'th': 8.8}


def thai(text):
    """Thai: U+200B between its words, but not where a line may not be broken"""
    from pythainlp.tokenize import word_tokenize
    out = ''
    for piece in re.split(r'([ -~]+)', text.replace(BREAK, '')):
        words = [piece] if not piece or piece.isascii() else word_tokenize(piece, engine='newmm')
        for w in words:
            glued = not out or not w or w[0] in 'ฯะาๅๆำ.,!?)" ' or '\u0e31' <= w[0] <= '\u0e3a' or '\u0e47' <= w[0] <= '\u0e4e' or out[-1] in 'เแโใไ("% '
            out += ('' if glued or (w.isascii() and out[-1].isascii()) else BREAK) + w
    return out


class Letters:
    def __init__(self, code):
        self.code = code
        path = os.path.join(HERE, 'fonts', FONT[code] + '.ttf')
        self.ft = freetype.Face(path)
        self.ft.set_pixel_sizes(0, EM)
        self.hb = hb.Font(hb.Face(hb.Blob.from_file_path(path)))
        self.upem = self.hb.face.upem
        self.units = {}     # (glyph, dx, dy, advance) in font units: its private character
        self.plain = set(map(chr, range(32, 127))) | set(ALPHABET.get(code, ''))

    def shape(self, text):
        """A line for the table: its Hindi or Arabic words shaped."""
        rx = SHAPED.get(self.code)
        if self.code == 'ja':
            import budoux
            text = re.sub('(?<=[。！？])(?=[^。！？」）])', BREAK, BREAK.join(budoux.load_default_japanese_parser().parse(text)))
            text = re.sub(BREAK + '+', BREAK, text)
            text = re.sub(BREAK + '(?=[ 、。！？…」）ー])|(?<=[ 「（])' + BREAK, '', text)
            text = re.sub('(?<=[ -~])' + BREAK + '(?=[ -~])', '', text)     # (not in %d, a Latin word)
        if self.code == 'zh':
            import logging
            import jieba
            jieba.setLogLevel(logging.ERROR)
            for w in ('快躲开 马力欧 影子马力欧 德尔菲诺 皮安塔 诺奇 比安科 里科 杰拉多 皮纳 西雷娜 科罗纳 埃尔托 拉克里玛 兰西亚 斯佩特罗 '
                      '克兰普斯 沙钟 雪车 饼干人 饼干屋 工场 腌鱼 布偶 云上赛车手 太阳精灵 太阳之门 吞食花 花毛毛 跳镜怪 酷霸王 小酷霸王 叠罗汉怪 翘翘鸭 泡泡鱼 害羞幽灵 害羞幽灵王 大牙鳗 大墨鱼 沙鸟 耀西 '
                      '碧姬 黛西号 扔人专家 屁股重击 球盖姆 坎卜斯 鲁道夫 姜饼人 地精 圣诞老人 冰球场 精灵队 士兵队 红硬币 蓝硬币 冰酒店 蒸汽波').split():
                jieba.add_word(w, 10000000)     # (names, never broken)
            # (a %d, a Latin word and its marks in one piece)
            text = BREAK.join(w for p in re.split(r'([ -~]+)', text) if p for w in ([p] if p.isascii() else jieba.cut(p)))
            text = re.sub(BREAK + '(?=[ 、。，：！？…”）])|(?<=[ “（])' + BREAK, '', text)
            text = re.sub('(?<=…)' + BREAK + '(?=…)', '', text)
        if self.code == 'th':
            text = thai(text)
        if not rx:
            self.plain |= set(text)
            return text
        return self.glyphs(text)

    def glyphs(self, text):
        rx = SHAPED[self.code]
        out = ''
        for piece in re.split(r'(%[-+ #0]*\d*(?:\.\d+)?[a-zA-Z%]| |\u200b)', text):
            if not re.search(rx.replace('\u200c', ''), piece):
                self.plain |= set(piece)
                out += piece
                continue
            buf = hb.Buffer()
            buf.add_str(piece)
            buf.guess_segment_properties()
            hb.shape(self.hb, buf)
            for i, p in zip(buf.glyph_infos, buf.glyph_positions):
                assert i.codepoint, (self.code, piece)
                key = (i.codepoint, p.x_offset, p.y_offset, p.x_advance)
                out += self.units.setdefault(key, chr(0xE000 + len(self.units)))
        return out

    def draw(self, out):
        """The picture, and the table's rows: character, its place in it, where it is drawn from the pen, its advance."""
        items = [(ord(c), self.ft.get_char_index(c), 0, 0, None) for c in sorted(self.plain) if c != '\n']
        items += [(ord(u), g, dx, dy, adv) for (g, dx, dy, adv), u in self.units.items()]
        cells = []
        for cp, g, dx, dy, adv in items:
            if chr(cp) == BREAK:
                cells.append((cp, None, 0, 0, 0))
                continue
            assert g, (self.code, hex(cp))
            self.ft.load_glyph(g, freetype.FT_LOAD_RENDER | freetype.FT_LOAD_NO_HINTING)
            s, b = self.ft.glyph, self.ft.glyph.bitmap
            k = EM / self.upem
            if adv is None:
                adv = self.hb.get_glyph_h_advance(g)
            im = Image.frombytes('L', (b.pitch, b.rows), bytes(b.buffer)).crop((0, 0, b.width, b.rows)) if b.rows else None
            if self.code in ('ja', 'zh') and chr(cp) in MARKS:
                dx = (EM * 0.06 - s.bitmap_left) / k
                adv = (b.width + EM * (0.34 if chr(cp) in '、。，．：！？' else 0.16)) / k
            cells.append((cp, im, s.bitmap_left + dx * k, s.bitmap_top + dy * k, adv * k))
        w = 1024
        pos, x, y, row = {}, 0, 0, 0
        for c in sorted(cells, key=lambda c: -(c[1].height if c[1] else 0)):
            if not c[1]:
                continue
            cw, ch = c[1].width + 2 * PAD, c[1].height + 2 * PAD
            if x + cw > w:
                x, y, row = 0, y + row, 0
            pos[c[0]] = (x, y, cw, ch)
            x, row = x + cw, max(row, ch)
        h = -(-(y + row) // 16) * 16
        a = Image.new('L', (w, h), 0)
        rows = []
        for cp, im, left, top, adv in cells:
            px, py, cw, ch = pos.get(cp, (0, 0, 0, 0))
            if im:
                a.paste(im, (px + PAD, py + PAD))
            rows.append('{0x%X, %d, %d, %d, %d, %.1ff, %.1ff, %.1ff}' % (cp, px, py, cw, ch, left - PAD, -top - PAD, adv))
        white = Image.new('L', (w, h), 255)
        Image.merge('RGBA', (white, white, white, a)).save(out, optimize=True)
        return w, h, rows


def tables(made, path):
    s = ['// Made by tools/lang/letters.py: the letters in mod/letters/<code>.png.', '#pragma once', '#include "letters.h"', '',
         'namespace letters {']
    for code, l in made.items():
        w, h, rows = l.draw('mod/letters/%s.png' % code)
        s.append('static const Letter k_%s[] = {' % code)
        for i in range(0, len(rows), 4):
            s.append('    ' + ', '.join(rows[i:i + 4]) + ',')
        s += ['};', 'static const Set kSet_%s = {"letters/%s.png", %d, %d, k_%s, sizeof k_%s / sizeof *k_%s, %.4ff, %.2ff, %s, %s};'
              % (code, code, w, h, code, code, code, SCALE[code] / 12 / EM, BASE[code] / 12, str(code in ('ar', 'fa')).lower(), str(code in LATIN).lower())]
        print('%s: %d letters, %d x %d' % (code, len(rows), w, h))
    s.append('} // namespace letters')
    open(path, 'w', encoding='utf-8').write('\n'.join(s) + '\n')
