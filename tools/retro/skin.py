import json,numpy as np
J=json.load(open('joints.json'))
def R(r):
    x,y,z=r;cx,sx,cy,sy,cz,sz=np.cos(x),np.sin(x),np.cos(y),np.sin(y),np.cos(z),np.sin(z)
    return np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])@np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])@np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]])
W={}
for j in J:
    M=np.eye(4);M[:3,:3]=R(j['r'])@np.diag(j['s']);M[:3,3]=j['t']
    W[j['name']]=(W[J[j['parent']]['name']]@M) if j['parent'] is not None and j['parent']>=0 else M
IB=json.load(open('ib.json'))
S=json.load(open('skin.json'));V=S['verts'];T=S['tris']
for v in V: v['w']=[['jnt_head' if j=='M_head_cap1' else j,w] for j,w in v['w']]  # the cap's joint sits at the head's, turned by nothing (pi about all three)
for t in T: t['joint']='jnt_head' if t['joint']=='M_head_cap1' else t['joint']
P=np.array([v['p'] for v in V])
# smooth normals: faces' area-weighted normals summed at welded positions
key=lambda p:tuple(np.round(p,2))
acc={}
for t in T:
    a,b,c=P[t['v']];n=np.cross(b-a,c-a)
    for i in t['v']: acc.setdefault(key(P[i]),np.zeros(3));acc[key(P[i])]+=n
N=np.array([acc[key(p)]/ (np.linalg.norm(acc[key(p)]) or 1) for p in P])
RED=(222,38,22);BROWN=(124,64,22)  # (the suits' colours: kRetroRed, kRetroBrown)
def colour(c,mat):
    r,g,b=c
    if mat=='cap' or (b>r+30) or (b>g+20 and r<130 and b>60): return RED      # his cap; the overalls (blue, and their dark seams)
    if mat.startswith('shoe') or (r>g+80 and r>b+60): return BROWN           # his shirt (red), his shoes
    return RED                                                                # (the overalls' seams)
joints=sorted({j for v in V for j,_ in v['w']})
ji={j:i for i,j in enumerate(joints)}
VC={}
for t in T:
    for i in t['v']:
        VC[i]=colour(V[i]['c'],t['mat'])
        if t['mat']=='clothes' and V[i]['p'][1]>85.5 and V[i]['p'][2]>0: VC[i]=BROWN  # the shirt under his chin, over the bib (Allebale's picture)
with open('/home/claude/christmas-additions/src/retro_suit_skin.h','w') as f:
    f.write("// The classic retro suit: Mario's own shirt and trousers, overalls' bib, shoes and cap (ma_mdl1's _mat_head, (2), (3), (4), (7))\n// at rest, made by a script (tools/retro/skin.js, skin.py) from the game's model: each corner where it is at rest, its normal\n// and the joints it moves with (weights, as the model's envelopes), so it is posed as his own clothes are; each corner's\n// colour from the model's picture there: his overalls (blue) and cap red, his shirt (red) and shoes brown, the front under his chin brown. kSkinRest: each joint's inverse bind matrix (the model's).\n")
    f.write('static const int kSkinJoints = %d;\nstatic const char* const kSkinJointName[] = {%s};\n'%(len(joints),', '.join('"%s"'%j for j in joints)))
    f.write('static const float kSkinRest[][3][4] = {\n')
    for j in joints:
        I=np.array(IB[j]).reshape(4,4) if j in IB else np.linalg.inv(W[j]).T; I=I.T if abs(I[3,:3]).sum()>1e-3 else I
        f.write('    {%s},\n'%', '.join('{%s}'%', '.join('%.6ff'%x for x in I[r]) for r in range(3)))
    f.write('};\nstruct SkinCorner { float p[3], n[3]; unsigned char j[3]; float w[3]; unsigned char c[3]; };\nstatic const SkinCorner kSkinCorners[] = {\n')
    for k,(v,n) in enumerate(zip(V,N)):
        w=v['w']+[[joints[0],0]]*(3-len(v['w']))
        f.write('    {{%.3ff, %.3ff, %.3ff}, {%.4ff, %.4ff, %.4ff}, {%s}, {%s}, {%d, %d, %d}},\n'%(*v['p'],*n,', '.join(str(ji[j]) for j,_ in w),', '.join('%.4ff'%x for _,x in w),*VC.get(k,(0,0,0))))
    f.write('};\nstatic const unsigned short kSkinTris[][4] = { // three corners, then 1 for his cap\n')
    for t in T: f.write('    {%d, %d, %d, %d},\n'%(*t['v'],t['mat']=='cap'))
    f.write('};\n')
print(joints)
# check: rest world matrices against the model's own rest pose for unweighted vertices: positions back-transformed must agree
