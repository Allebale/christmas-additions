# Level 171 from 170 (Dec 19, Allebale): episode 7's fly-in closes in on a red coin, episode 8's on the Yule goat
# (Point A far up and out, Point B close, on one line through it: the camera looks along A to B)
import json, sys, math
L = json.load(open(sys.argv[1]))
def aim(t, u, d1, d2):
    n = math.sqrt(sum(x * x for x in u)); u = [x / n for x in u]
    return {'a': [round(t[i] + u[i] * d1) for i in range(3)], 'b': [round(t[i] + u[i] * d2) for i in range(3)]}
L['episodes'][6]['flyIn'] = aim([-6196, 3106, -405], [0.3, 0.75, -0.6], 5000, 600)
L['episodes'][7]['flyIn'] = aim([10100, 50, 6790], [-0.6, 0.45, -0.66], 5000, 900)
print(L['episodes'][6]['flyIn'], L['episodes'][7]['flyIn'])
json.dump(L, open(sys.argv[2], 'w'), separators=(',', ':'))
