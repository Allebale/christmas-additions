# Level 175 to 177 (Dec 29, Allebale): the Ice Cave only. The old houses and floors out, an own town with no holes in their places,
# the shadows that lay on them out, holes in the cave closed. python3 level175.py in.smsworld out.smsworld
import sys, json, os, hashlib, collections, base64, numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'icetown'))
import town, kit, cave_fix
def ident(s): return 'model-' + hashlib.sha1(s.encode()).hexdigest()[:12]
def main(src, out):
    D = json.load(open(src)); S = next(s for s in D['sublevels'] if s['name'] == 'Ice Cave'); others = [json.dumps(s) for s in D['sublevels'] if s is not S]
    solid, d1, d2, feet, fl, G = town.build(S, log=lambda *a: None); walk = kit.Mesh(); M = {m['id']: m for m in S['models']}; things = town.Ground(town.tris_of(M, S['pieces'], lambda p: not any(w in p['label'] for w in ('lake', 'shadows')))); town.walkways(fl, feet, G, walk, d2, log=lambda *a: None, things=things)
    S['pieces'] = [p for p in S['pieces'] if p['kind'] not in ('prefab', 'floor')]
    for m, name, sol, ground in ((solid, 'Ice Cave town: houses', True, 'stone'), (walk, 'Ice Cave town: walkways', True, 'wood'), (d1, 'Ice Cave town: windows, snow and lights 1 (not solid)', False, 'snow'), (d2, 'Ice Cave town: windows, snow and lights 2 (not solid)', False, 'snow')):
        i = ident(name); assert m.corners() < 65000, (name, m.corners()); S['models'].append(m.model(i, name)); S['pieces'].append(dict(uid='p' + i[6:], kind='model', ref=i, label=name, position=[0, 0, 0], yaw=0, scale=1, solid=sol, ground=ground))
    for A in cave_fix.lists(S): next(a for a in A if a['key'] == 'WoodBox:woodbox' and a['transform']['position'] == [10460, -3465, -902])['transform']['position'] = [10460, -3357, -1430]  # it stood inside the open end of an old shop
    for a in [a for A in cave_fix.lists(S) for a in A]:  # the logs that held the old floors up: their tops came through the planks
        p = a['transform']['position']
        if a['key'] == 'RiccoLog:riccolog': p[1] -= 100 if p[1] < -3700 else 75
    cave_fix.run(S)
    # files of their own: at most five names (four where the stage has a river): the big ones first, the small in the stage's own model
    first = ['Ice Cave: the cavern', 'Ice Cave town: windows, snow and lights 1', 'Ice Cave town: windows, snow and lights 2', 'Ice Cave: shadows', 'Ice Cave: icicles']; rank = lambda m: next((i for i, f in enumerate(first) if m['label'].startswith(f)), 9)
    S['models'].sort(key=rank)
    for m in S['models']:
        if rank(m) < 9: m['separate'] = True
        else: m.pop('separate', None)
    next(r for r in D['requires'] if r['id'] == 'christmas-additions')['version'] = '1.20.0'
    assert others == [json.dumps(s) for s in D['sublevels'] if s is not S]; json.dump(D, open(out, 'w'), ensure_ascii=False, separators=(',', ':')); print('models', len(S['models']), 'pieces', len(S['pieces']), {m['label']: m['triangles'] for m in S['models']})
if __name__ == '__main__': main(*sys.argv[1:3])
