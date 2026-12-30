# Level 180 from 179: the level's name, description and episode names in the eight newest languages (Allebale, Dec 30:
# "The episode names in Santas Village does not have the new languages"). Indonesian and Icelandic in the game's own
# letters (names); the others in letters only their packs' fonts have (packNames, checked against the launcher's
# src/language-letters.json); Persian as the game draws it, shaped and turned round.
#   python3 tools/level180.py <179.smsworld> <180.smsworld> <the launcher's src/language-letters.json>
import json, sys
sys.path[:0] = ['/home/claude/sms-languages/tools/world', '/home/claude/sms-languages/tools', '/home/claude/sms-languages/builder/translation-kit']
NAMES = {
 'id': ['Desa Santa', 'Gnom di atas kastel', 'Bengkel Santa', 'Balap kereta salju', 'Gua Es (beta)', 'Laga hoki besar', 'Super Mario Bros', 'Koin merah', 'Krampus dan kambing Yule'],
 'is': ['Þorp jólasveinsins', 'Dvergar á kastalanum', 'Verkstæði jólasveinsins', 'Sleðakeppnin', 'Íshellirinn (beta)', 'Stóri hokkíleikurinn', 'Super Mario Bros', 'Rauðu peningarnir', 'Krampus og jólageitin'],
 'tr': ['Noel Baba Köyü', 'Kaledeki cinler', "Noel Baba'nın atölyesi", 'Kızak yarışı', 'Buz Mağarası (beta)', 'Büyük hokey maçı', 'Super Mario Bros', 'Kırmızı paralar', 'Krampus ve Yule keçisi'],
 'cs': ['Santova vesnice', 'Skřeti na hradě', 'Santova dílna', 'Závod saní', 'Ledová jeskyně (beta)', 'Velký hokejový zápas', 'Super Mario Bros', 'Červené mince', 'Krampus a slaměný kozel'],
 'vi': ['Làng Ông già Noel', 'Quỷ lùn trên lâu đài', 'Xưởng của Ông già Noel', 'Cuộc đua xe trượt tuyết', 'Hang băng (beta)', 'Trận khúc côn cầu lớn', 'Super Mario Bros', 'Những đồng xu đỏ', 'Krampus và dê rơm'],
 'el': ['Το χωριό του Άη Βασίλη', 'Τελώνια στο κάστρο', 'Το εργαστήρι του Άη Βασίλη', 'Ο αγώνας με έλκηθρα', 'Η παγωμένη σπηλιά (beta)', 'Ο μεγάλος αγώνας χόκεϊ', 'Super Mario Bros', 'Τα κόκκινα νομίσματα', 'Ο Κράμπους και η κατσίκα'],
 'fa': ['دهکده بابانوئل', 'کوتوله‌ها روی قلعه', 'کارگاه بابانوئل', 'مسابقه سورتمه', 'غار یخی (آزمایشی)', 'بازی بزرگ هاکی', 'Super Mario Bros', 'سکه‌های قرمز', 'کرامپوس و بز یول'],
 'th': ['หมู่บ้านซานตา', 'ภูตบนปราสาท', 'โรงงานของซานตา', 'แข่งเลื่อนหิมะ', 'ถ้ำน้ำแข็ง (เบต้า)', 'ฮอกกี้นัดใหญ่', 'Super Mario Bros', 'เหรียญแดง', 'แครมปัสกับแพะฟาง'],
}
DESCRIPTIONS = {
 'id': 'Bantu Santa menyelamatkan Natal dari Bowser Jr. Kunjungi desa Natal bersalju dan bengkel Santa.',
 'is': 'Hjálpaðu jólasveininum að bjarga jólunum frá Bowser Jr. Heimsæktu snævi þakið jólaþorp og verkstæði jólasveinsins.',
}
OWN = set('ÁÉÍÓÚÝÞÆÖÐáéíóúýþæöð')          # Icelandic's letters, in the game's fonts


def letters(text, list_):                   # as the game's port_text_in_letters: the longest letter first
    i, most = 0, max(map(len, list_))
    while i < len(text):
        n = next((n for n in range(most, 0, -1) if text[i:i + n] in list_ and i + n <= len(text)), 0)
        if not n:
            assert ord(text[i]) < 0x80, (text, text[i:i + 3])
            n = 1
        i += n


if __name__ == '__main__' and len(sys.argv) > 3:
    import make
    L, LET = json.load(open(sys.argv[1])), json.load(open(sys.argv[3]))
    assert len(L['episodes']) == 8
    for code, t in NAMES.items():
        assert len(t) == 9
        if code == 'fa':
            t = [(setattr(make.visual, 'at', (0, 0)), make.visual(x, [0, 0]))[1] for x in t]
        key = 'names' if code in ('id', 'is') else 'packNames'
        for x in t:
            if key == 'packNames':
                for pack in (code, code + '-eclipse'):
                    letters(x, LET[pack]['letters'])
            else:
                assert all(ord(c) < 0x80 or c in OWN for c in x), x
        L.setdefault(key, {})[code] = t[0]
        for e, n in zip(L['episodes'], t[1:]):
            e.setdefault(key, {})[code] = n
    L['descriptions'].update(DESCRIPTIONS)
    json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'), ensure_ascii=False)
