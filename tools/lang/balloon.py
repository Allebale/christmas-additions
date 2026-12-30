"""The mod's lines in the game's own speech balloons, in the languages whose letters only their language pack's font has
(the launcher's packs, Allebale/sms-languages): src/balloon_letters.h, read by src/balloon.h. The letters each pack's
font has and their widths are in pack_letters.json (those both of its packs have, Sunshine's and Eclipse's). A Hindi or
Arabic word is written with private characters in the mod's tables (letters.py): here each has the word as the pack has
it, an Arabic one's letters joined and from left to right. make.py calls it. Needs arabic-reshaper."""
import json
import os
import re

import letters

HERE = os.path.dirname(os.path.abspath(__file__))
HINDI = re.compile('(?:[\u0915-\u0939]\u093c?\u094d)*[\u0915-\u0939]\u093c?(?:\u094d|[\u093e-\u094c])?[\u0900-\u0903]*'
                   '|[\u0904-\u0914][\u0900-\u0903]*|.', re.S)
THAI = re.compile('[\u0e01-\u0e2e][\u0e31\u0e34-\u0e3a\u0e47-\u0e4e]*\u0e33?|.', re.S)
WORDS = ('hi', 'ar', 'fa', 'th')     # shaped, so given word by word
LTR = re.compile(r'[A-Za-z0-9](?:[A-Za-z0-9 .,:\'/&_+!*-]*[A-Za-z0-9])?')
MIRROR = {'(': ')', ')': '('}
SAME = {'«': '"', '»': '"', '“': '"', '”': '"', '—': '-', '–': '-', '…': '...'}    # (balloon.h has the same)
_shaper = None


def arabic(word):
    global _shaper
    if _shaper is None:
        import arabic_reshaper
        _shaper = arabic_reshaper.ArabicReshaper({'delete_harakat': True, 'delete_tatweel': False, 'support_ligatures': True,
                                                  'RIAL SIGN': False, 'ARABIC LIGATURE ALLAH': False})
    s = _shaper.reshape(re.sub('[\u064b-\u0652]', '', word)).replace('\u200c', '')
    runs, pos = [], 0
    for m in LTR.finditer(s):
        runs += list(s[pos:m.start()]) + [m.group(0)]
        pos = m.end()
    runs += list(s[pos:])
    return ''.join(MIRROR.get(r, r) for r in reversed(runs))


def c(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def table(raw, made, path):
    """raw: {code: {english: text}}; made: letters.Letters by code, their words shaped."""
    pack = json.load(open(os.path.join(HERE, 'pack_letters.json'), encoding='utf-8'))
    plain = pack.pop('plain')
    s = ["// Made by tools/lang/balloon.py: the letters the language packs' fonts have, for the game's speech balloons.", '#pragma once',
         '#include "balloon.h"', '', 'namespace balloon {',
         'static const unsigned char kPlain[95] = {%s}; // the width of each, from the space' % ', '.join(map(str, plain))]
    lost = {}
    for code, widths in pack.items():
        used, words = set(), {}
        for text in raw[code].values():
            for a, b in SAME.items():
                if a not in widths:
                    text = text.replace(a, b)
            if code not in WORDS:
                used |= {ch for ch in text if ch in widths}
                for ch in text:
                    if ch not in widths and not ch.isascii():
                        lost.setdefault(code, set()).add(ch)
                continue
            text = letters.thai(text) if code == 'th' else text
            for piece in re.split(r'(%[-+ #0]*\d*(?:\.\d+)?[a-zA-Z%]| |\u200b)', text):
                shown = made[code].glyphs(piece)
                if shown == piece:
                    continue
                given = arabic(piece) if code in ('ar', 'fa') else piece
                units = list(given) if code in ('ar', 'fa') else (HINDI if code == 'hi' else THAI).findall(given)
                if all(u in widths or ' ' <= u <= '~' for u in units):
                    words[shown] = (given, sum(widths[u] if u in widths else plain[ord(u) - 32] for u in units))
                else:
                    lost.setdefault(code, set()).add(piece)
        if used:
            s.append('static const Letter kLetters_%s[] = {%s};' % (code, ', '.join('{0x%X, %d}' % (ord(ch), widths[ch]) for ch in sorted(used))))
            s.append('static const Set kSet_%s = {kLetters_%s, sizeof kLetters_%s / sizeof(Letter), 0, 0, false};' % (code, code, code))
        else:
            s.append('static const Word kWords_%s[] = {' % code)
            s += ['    {%s, %s, %d},' % (c(k), c(words[k][0]), words[k][1]) for k in sorted(words, key=lambda k: k.encode())]
            s += ['};', 'static const Set kSet_%s = {0, 0, kWords_%s, sizeof kWords_%s / sizeof(Word), %s};' % (code, code, code, 'true' if code in ('ar', 'fa') else 'false')]
    s.append('} // namespace balloon')
    open(path, 'w', encoding='utf-8').write('\n'.join(s) + '\n')
    for code, what in lost.items():
        print("%s: not in its pack's font, those lines are drawn on the screen: %s" % (code, ' '.join(sorted(what))))
