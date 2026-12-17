# The retro suit of blocks' triangles (clothes.json, for vox.py) from skin.js's skin.json: his clothes (not his cap: retro_cap_cells.h),
# each with its colour by the model's picture under its middle: the overalls (blue) red, the shirt (red) and shoes brown, bare skin skin.
import json
S=json.load(open('skin.json'));V=S['verts']
RED,BROWN,SKIN=1,2,4
def cls(t):
    if t['mat'].startswith('shoe'): return BROWN
    r,g,b=t['c']
    if r>g+80 and r>b+60: return BROWN
    if r>220 and 150<g<215 and b<g: return SKIN
    return RED
out=[{'mat':t['mat'],'joint':t['joint'],'p':[V[i]['p'] for i in t['v']],'cls':cls(t)} for t in S['tris'] if t['mat']!='cap']
json.dump(out,open('clothes.json','w'))
