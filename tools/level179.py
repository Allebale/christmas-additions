# Level 179 from 177 (178 had them all in names: an older launcher wrote them for a game that showed ?????)
# The level: the level's name, description and episode names in the launcher's newer languages
# (Allebale, Dec 29). Arabic as the game draws it (shaped, right to left turned): sms-languages' make.py does it.
import json, sys
sys.path[:0] = ['/home/claude/sms-languages/tools/world', '/home/claude/sms-languages/tools', '/home/claude/sms-languages/builder/translation-kit']
NAMES = {
 'fi': ['Joulupukin kylä', 'Menninkäiset linnan katolla', 'Joulupukin paja', 'Rekikisa', 'Jääluola (beta)', 'Suuri jääkiekko-ottelu', 'Super Mario Bros', 'Punaiset kolikot', 'Krampus ja olkipukki'],
 'uk': ['СЕЛО САНТИ', 'Гноми на даху замку', 'Майстерня Санти', 'Перегони на санях', 'Крижана печера (бета)', 'Великий хокейний матч', 'Super Mario Bros', 'Червоні монети', "Крампус і різдвяний козел"],
 'ru': ['ДЕРЕВНЯ САНТЫ', 'Гномы на замке', 'Мастерская Санты', 'Гонка на санях', 'Ледяная пещера (бета)', 'Большой хоккейный матч', 'Super Mario Bros', 'Красные монеты', 'Крампус и йольский козёл'],
 'ko': ['산타 마을', '성 위의 노움들', '산타의 공방', '썰매 경주', '얼음 동굴 (베타)', '하키 대결전', 'Super Mario Bros', '빨간 동전', '크람푸스와 염소'],
 'hi': ['सैंटा का गाँव', 'महल पर शैतान', 'सैंटा का कारख़ाना', 'बर्फ़ पर दौड़', 'बर्फ़ की गुफा (बीटा)', 'हाकी का बड़ा मैच', 'Super Mario Bros', 'लाल सिक्के', 'Krampus और बकरा'],
 'ar': ['قرية سانتا', 'العفاريت فوق القلعة', 'ورشة سانتا', 'سباق الزلاجات', 'الكهف الجليدي (تجريبي)', 'مباراة الهوكي الكبرى', 'Super Mario Bros', 'القطع الحمراء', 'كرامبوس وتيس القش'],
 'ja': ['サンタの村', 'お城の上のノームたち', 'サンタの工房', 'ソリレース', '氷の洞くつ（ベータ）', 'アイスホッケー大試合', 'Super Mario Bros', '赤コイン', 'クランプスとわらのヤギ'],
 'zh': ['圣诞老人村', '城堡上的地精', '圣诞老人的玩具房', '雪车大赛', '冰洞（测试版）', '冰球大赛', 'Super Mario Bros', '红硬币', 'Krampus来袭'],
}

import make
def shown(t):
    make.visual.at = (0, 0)
    return make.visual(t, [0, 0])
DESCRIPTION_FI = 'Auta Joulupukkia pelastamaan joulu Bowser Jr:ltä. Vieraile lumisessa joulukylässä ja Joulupukin pajassa.'
if __name__ == '__main__' and len(sys.argv) > 2:
    L = json.load(open(sys.argv[1]))
    assert len(L['episodes']) == 8
    for code, t in NAMES.items():
        if code == 'ar':
            t = [shown(x) for x in t]
        key = 'names' if code == 'fi' else 'packNames'
        L.setdefault(key, {})[code] = t[0]
        for e, n in zip(L['episodes'], t[1:]):
            e.setdefault(key, {})[code] = n
    L['descriptions']['fi'] = DESCRIPTION_FI
    json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'), ensure_ascii=False)
