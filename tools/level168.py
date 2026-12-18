# Level 168 from 167 (Dec 18): the 100-coin Shines one number in every version again (the World editor of that day gave
# each episode's copy a new number when the level was saved): Workshop 15, Ice Cave 29, Super Mario Bros 14, main 28
import json, sys
L = json.load(open(sys.argv[1]))
want = {"Santa's Workshop": 15, 'Ice Cave': 29, 'Super Mario Bros': 14}
n = 0
for s in L['sublevels']:
    for lst in [s['added']] + [e.get('added') or [] for e in s['episodes']]:
        for o in lst:
            if o.get('type') == 'Shine' and o.get('appear') == 'coins100': o['shine'] = want[s['name']]; n += 1
for lst in [L['added']] + [e.get('added') or [] for e in L['episodes']]:
    for o in lst:
        if o.get('type') == 'Shine' and o.get('appear') == 'coins100': o['shine'] = 28; n += 1
print('100-coin Shines', n, 'episodes', [e.get('shine') for e in L['episodes']])
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
