# Level 164 from 163 (Dec 18, Allebale): the Shines trimmed to 16. Each episode's own Shine only in its own episode's
# version (Workshop top 5 in episode 2, the Ice Cave's 6 in episode 4, Lakitu's 13 in episode 7); a 100-coin Shine for each
# level, one number in all its versions (main 28, Workshop 15, Ice Cave 29, Super Mario Bros 14); a red coin Shine for each
# in episode 6 (main 24, Workshop 30, Ice Cave 31, Super Mario Bros 32; 8 of the stage's coins made red, spread out). The
# Ice Cave gets 48 more coins (it had 62: no way to 100), on its shore and islands (level164-icecoins.json).
import json, sys, copy, math
L = json.load(open(sys.argv[1])); coinsIce = json.load(open(sys.argv[3]))
sub = {s['name']: s for s in L['sublevels']}
ws, ice, smb = sub["Santa's Workshop"], sub['Ice Cave'], sub['Super Mario Bros']
shines = lambda l: [o for o in l if o.get('type') == 'Shine']
redT = [o for o in L['episodes'][5]['added'] if o['type'] == 'CoinRed'][0]
c100T = [o for o in ws['added'] if o.get('appear') == 'coins100'][0]
redShT = [o for o in L['episodes'][5]['added'] if o.get('appear') == 'redcoins'][0]
coinT = [o for o in ice['added'] if o['type'] == 'Coin' and not o.get('name')][0]
uidn = [0]
def mk(t, at, **kw):
    o = copy.deepcopy(t); uidn[0] += 1; o['uid'] = 'l164-%d' % uidn[0]
    o['transform'] = {'position': [round(v) for v in at], 'rotation': [0, 0, 0], 'scale': [1, 1, 1]}
    o.pop('name', None); o.update(kw); return o
def versions(s):  # (episode index or -1 for the default, list)
    return [(-1, s['added'])] + [(i, e['added']) for i, e in enumerate(s['episodes']) if e.get('added')]
def setShines(s, main_no, main_ep, c100_no):
    for ep, lst in versions(s):
        for o in shines(lst):
            if o.get('appear') == 'coins100': o['shine'] = c100_no
        keep = []
        for o in lst:
            if o.get('type') == 'Shine' and not o.get('appear'):
                if ep != main_ep: continue
                o['shine'] = main_no
            keep.append(o)
        lst[:] = keep
        if not any(o.get('appear') == 'coins100' for o in lst):
            lst.append(mk(c100T, c100T['transform']['position'], shine=c100_no))
def spread(lst, n=8):
    cs = [o for o in lst if o['type'] == 'Coin' and not o.get('name')]
    P = lambda o: o['transform']['position']
    pick = [cs[0]]
    while len(pick) < n:
        pick.append(max(cs, key=lambda c: min(math.dist(P(c), P(p)) for p in pick)))
    return pick
def redCoins(s, no):
    lst = s['episodes'][5]['added']
    assert lst, s['name']
    for c in spread(lst):
        i = lst.index(c); lst[i] = mk(redT, c['transform']['position'])
    lst.append(mk(redShT, redShT['transform']['position'], shine=no))
# Ice Cave coins first (every version)
for ep, lst in versions(ice):
    for p in coinsIce: lst.append(mk(coinT, (p[0], p[1] + 60, p[2])))
setShines(ws, 5, 1, 15)
setShines(ice, 6, 3, 29)
setShines(smb, 13, 6, 14)
for o in L['added']: pass
if not any(o.get('appear') == 'coins100' for o in L['added']):
    L['added'].append(mk(c100T, (0, 300, 20000), shine=28))
redCoins(ws, 30); redCoins(ice, 31); redCoins(smb, 32)
L['episodes'][3]['shine'] = 6
# report
nums = {}
def note(w, l):
    for o in shines(l or []): nums.setdefault(o['shine'], set()).add((w, o.get('appear') or 'main'))
note('main', L['added'])
for i, e in enumerate(L['episodes']): note('main ep%d' % (i + 1), e.get('added'))
for s in L['sublevels']:
    for ep, lst in versions(s): note('%s %s' % (s['name'], 'default' if ep < 0 else 'ep%d' % (ep + 1)), lst)
for k in sorted(nums): print(k, sorted(nums[k]))
print('shines', len(nums), 'episodes', [e['shine'] for e in L['episodes']])
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
