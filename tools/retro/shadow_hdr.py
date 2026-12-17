# Shadow Mario's body for Krampus (christmas_additions.cpp: shadowPose): all of Mario's own model but his other shirt (ma_mdl1, at
# rest), each corner with its normal, the joints it moves with (weights), and which part it is; his skeleton (each joint's parent and
# place and turn in it at rest, Rz Ry Rx) to pose him, and each joint's inverse bind matrix. Made by tools/retro/shadow.js and this.
import json,numpy as np
J=json.load(open('joints.json'))
def R(r):
    x,y,z=r;cx,sx,cy,sy,cz,sz=np.cos(x),np.sin(x),np.cos(y),np.sin(y),np.cos(z),np.sin(z)
    return np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])@np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])@np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]])
W={}
for j in J:
    M=np.eye(4);M[:3,:3]=R(j['r']);M[:3,3]=j['t']
    W[j['name']]=(W[J[j['parent']]['name']]@M) if j['parent']>=0 else M
IB=json.load(open('ib.json'))
S=json.load(open('shadow.json'));V=S['verts'];T=S['tris']
P=np.array([v['p'] for v in V])
key=lambda p:tuple(np.round(p,2))
acc={}
for t in T:
    a,b,c=P[t['v']];n=np.cross(b-a,c-a)
    for i in t['v']: acc.setdefault(key(P[i]),np.zeros(3));acc[key(P[i])]+=n
N=np.array([acc[key(p)]/(np.linalg.norm(acc[key(p)]) or 1) for p in P])
PART={'clothes':0,'shoeR':0,'shoeL':0,'cap':0,'gloveA':1,'gloveB':1,'face':2,'mouth':3,'eyeL':4,'eyeR':4}
part={}
for t in T:
    for i in t['v']: part[i]=PART[t['mat']]
names=[j['name'] for j in J]; ji={n:i for i,n in enumerate(names)}
with open('/home/claude/christmas-additions/src/shadow_mario_skin.h','w') as f:
    f.write("// Shadow Mario's body (Krampus, episode 8): all of Mario's own model but his other shirt (ma_mdl1 at rest), made by a script\n// (tools/retro/shadow.js, shadow_hdr.py): each corner with its normal, the joints it moves with (weights, the model's envelopes) and\n// its part (0 clothes, cap and shoes, 1 gloves, 2 face, 3 mouth, 4 eyes); his skeleton (each joint's parent, and its place and\n// turn in it at rest, composed Rz Ry Rx) to pose him, and each joint's inverse bind matrix.\n")
    f.write('struct ShJoint { const char* name; int parent; float t[3], r[3]; float inv[3][4]; };\nstatic const ShJoint kShJoints[] = {\n')
    for j in J:
        n=j['name']
        I=np.array(IB[n]).reshape(4,4) if n in IB else None
        if I is not None and abs(I[3,:3]).sum()>1e-3: I=I.T
        if I is None: I=np.linalg.inv(W[n])
        f.write('    {"%s", %d, {%.4ff, %.4ff, %.4ff}, {%.6ff, %.6ff, %.6ff}, {%s}},\n'%(n,j['parent'],*j['t'],*j['r'],', '.join('{%s}'%', '.join('%.6ff'%x for x in I[r]) for r in range(3))))
    f.write('};\nstatic const int kShJointCount = %d;\nstruct ShCorner { float p[3], n[3]; unsigned char j[3]; float w[3]; unsigned char part; };\nstatic const ShCorner kShCorners[] = {\n'%len(J))
    for k,(v,n) in enumerate(zip(V,N)):
        w=[[('jnt_head' if a=='M_head_cap1' else a),b] for a,b in v['w']]
        w=w+[[w[0][0],0]]*(3-len(w))
        f.write('    {{%.3ff, %.3ff, %.3ff}, {%.4ff, %.4ff, %.4ff}, {%s}, {%s}, %d},\n'%(*v['p'],*n,', '.join(str(ji[a]) for a,_ in w),', '.join('%.4ff'%b for _,b in w),part.get(k,0)))
    f.write('};\nstatic const unsigned short kShTris[][3] = {\n')
    for t in T: f.write('    {%d, %d, %d},\n'%tuple(t['v']))
    f.write('};\n')
