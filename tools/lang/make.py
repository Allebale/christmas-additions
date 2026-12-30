#!/usr/bin/env python3
"""The mod's translations: every T("...") and N_("...") in src/*.cpp, and lang/<code>.json (English -> the
language's text) for French, German, Spanish, Italian, Polish, Brazilian Portuguese, Swedish, Danish, Norwegian, Finnish,
Ukrainian, Russian, Korean, Hindi, Arabic, Japanese, Chinese, Greek, Persian, Turkish, Czech, Vietnamese, Thai, Indonesian and Icelandic, made into
src/translations.h (lang.h reads it), and the
letters (letters.py). Lists what has no translation yet, and lines whose %d, %s... differ
from the English. Run from the mod's folder: python3 tools/lang/make.py [--missing CODE]"""
import glob
import json
import os
import re
import sys

CODES = ['fr', 'de', 'es', 'it', 'pl', 'pt', 'sv', 'da', 'nb', 'fi', 'uk', 'ru', 'ko', 'hi', 'ar', 'ja', 'zh', 'el', 'fa', 'tr', 'cs', 'vi', 'th', 'id', 'is']
# lines only the Mods menu shows (TM()) stay in English in these: the game's menu font lacks their letters
MENU_ENGLISH = CODES[10:-2] + ['is']
LIT = r'"((?:[^"\\]|\\.)*)"'


def unescape(s):
    return s.encode('latin-1', 'backslashreplace').decode('unicode_escape').encode('latin-1').decode('utf-8')


def strings():
    seen = []
    for f in sorted(glob.glob('src/*.cpp')):
        src = open(f, encoding='utf-8').read()
        for m in re.finditer(r'\b(?:T|TM|N_)\(\s*' + LIT + r'(?:\s*' + LIT + r')*\s*\)', src):
            parts = re.findall(LIT, m.group(0))
            s = ''.join(unescape(p) for p in parts)
            if s and s not in seen:
                seen.append(s)
    return seen


def menu_only():
    src = ''.join(open(f, encoding='utf-8').read() for f in sorted(glob.glob('src/*.cpp')))
    found = lambda name: {''.join(unescape(p) for p in re.findall(LIT, m.group(0)))
                          for m in re.finditer(r'\b(?:%s)\(\s*' % name + LIT + r'(?:\s*' + LIT + r')*\s*\)', src)}
    return found('TM') - found('T|N_')


def specs(s):
    return re.findall(r'%[-+ #0]*\d*(?:\.\d+)?[a-zA-Z%]', s)


def c(s):
    out = ''
    for ch in s:
        if ch in '\\"':
            out += '\\' + ch
        elif ch == '\n':
            out += '\\n'
        else:
            out += ch
    return '"' + out + '"'


def main():
    en = strings()
    tables = {}
    for code in CODES:
        path = 'lang/%s.json' % code
        tables[code] = json.load(open(path, encoding='utf-8')) if os.path.exists(path) else {}
    if '--missing' in sys.argv:
        code = sys.argv[sys.argv.index('--missing') + 1]
        print(json.dumps([s for s in en if s not in tables[code]], ensure_ascii=False, indent=1))
        return
    bad = 0
    menu = menu_only()
    for code in CODES:
        missing = [s for s in en if not tables[code].get(s) and not (code in MENU_ENGLISH and s in menu)]
        unused = [s for s in tables[code] if s not in en]
        if missing:
            print('%s: %d without a translation' % (code, len(missing)))
        if unused:
            print('%s: %d no longer used: %s' % (code, len(unused), unused[:3]))
        for s in en:
            t = tables[code].get(s)
            if t and specs(t) != specs(s):
                print('%s: %r has %s, the English %s' % (code, t, specs(t), specs(s)))
                bad += 1
    import letters
    made, raw = {}, {}
    for code in letters.FONT:
        made[code] = letters.Letters(code)
        raw[code] = {k: tables[code][k] for k in en if tables[code].get(k)}
        tables[code] = {k: made[code].shape(tables[code][k]) for k in en if tables[code].get(k)}
    letters.tables(made, 'src/letter_tables.h')
    import balloon
    balloon.table(raw, made, 'src/balloon_letters.h')
    lines = ['// Made by tools/lang/make.py from lang/*.json: edit those, not this.', '#pragma once',
             '#include "lang.h"', '', 'static const lang::Entry kTranslations[] = {']
    for s in en:
        lines.append('    {%s, {%s}},' % (c(s), ', '.join(c(tables[code].get(s, '')) for code in CODES)))
    lines.append('};')
    open('src/translations.h', 'w', encoding='utf-8').write('\n'.join(lines) + '\n')
    print('%d lines, src/translations.h written' % len(en))
    sys.exit(1 if bad else 0)


main()
