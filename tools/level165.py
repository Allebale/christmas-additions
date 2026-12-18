# Level 165 from 164 (Dec 18): episode 6 (The Red Coins) leads to the Ice Cave and Super Mario Bros too (the well open and
# the castle's exit as in episodes 4 and 7: their stage exits copied in, the well's cover piece left out and the exit's
# piece put in for episode 6), so their red coin Shines can be got there
import json, sys, copy
L = json.load(open(sys.argv[1]))
EP = 5  # episode 6
eps = L['episodes']
def exitTo(i, scene):
    return [o for o in eps[i]['added'] if o['type'] == 'MapObjChangeStage' and o.get('exit', {}).get('scene') == scene][0]
for src, scene in ((3, 'bianco2'), (6, 'bianco3')):
    assert not any(o.get('exit', {}).get('scene') == scene for o in eps[EP]['added'])
    o = copy.deepcopy(exitTo(src, scene)); o['uid'] = 'l165-exit-' + scene; eps[EP]['added'].append(o)
n = 0
for p in L['pieces']:
    e = p.get('episodes')
    if e == [0, 1, 2, 4, 5, 6, 7]: p['episodes'] = [0, 1, 2, 4, 6, 7]; n += 1   # the well's cover
    elif e == [6]: p['episodes'] = [5, 6]; n += 1                               # Super Mario Bros' way in
print('pieces changed', n)
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
