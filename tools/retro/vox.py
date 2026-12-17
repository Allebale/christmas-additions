import json,numpy as np
J=json.load(open('joints.json'))
def R(r):
    x,y,z=r;cx,sx,cy,sy,cz,sz=np.cos(x),np.sin(x),np.cos(y),np.sin(y),np.cos(z),np.sin(z)
    return np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])@np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])@np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]])
W={}
for i,j in enumerate(J):
    M=np.eye(4);M[:3,:3]=R(j['r'])@np.diag(j['s']);M[:3,3]=j['t']
    W[j['name']]=(W[J[j['parent']]['name']]@M) if j['parent'] is not None and j['parent']>=0 else M
T=json.load(open('clothes.json'))
RED,BROWN=1,2
def colour(t):
    if t['mat'] in ('shoeR','shoeL'): return BROWN
    if t['mat']=='bib': return RED
    if t['mat'].startswith('glove'): return None
    j=t['joint']
    if j.startswith(('jnt_arm','jnt_sldr','jnt_hand','jnt_chest')): return BROWN
    return RED
def pt_tri(p,a,b,c):
    ab=b-a;ac=c-a;ap=p-a;d1=ab@ap;d2=ac@ap
    if d1<=0 and d2<=0: return np.linalg.norm(p-a)
    bp=p-b;d3=ab@bp;d4=ac@bp
    if d3>=0 and d4<=d3: return np.linalg.norm(p-b)
    vc=d1*d4-d3*d2
    if vc<=0 and d1>=0 and d3<=0: v=d1/(d1-d3); return np.linalg.norm(p-(a+v*ab))
    cp=p-c;d5=ab@cp;d6=ac@cp
    if d6>=0 and d5<=d6: return np.linalg.norm(p-c)
    vb=d5*d2-d1*d6
    if vb<=0 and d2>=0 and d6<=0: w=d2/(d2-d6); return np.linalg.norm(p-(a+w*ac))
    va=d3*d6-d5*d4
    if va<=0 and (d4-d3)>=0 and (d5-d6)>=0: w=(d4-d3)/((d4-d3)+(d5-d6)); return np.linalg.norm(p-(b+w*(c-b)))
    denom=1/(va+vb+vc);v=vb*denom;w=vc*denom;return np.linalg.norm(p-(a+ab*v+ac*w))
step=3.0;th=step*0.62
groups={}
for t in T:
    c=colour(t)
    if c is None: continue
    Mi=np.linalg.inv(W[t['joint']])
    P=np.array([ (Mi@np.array([*p,1]))[:3] for p in t['p']])
    groups.setdefault(t['joint'],[]).append((P,c))
out=[]
for jn,tris in groups.items():
    allp=np.vstack([P for P,_ in tris]);lo=allp.min(0)-step;hi=allp.max(0)+step
    n=np.ceil((hi-lo)/step).astype(int)
    G=np.zeros(n,int)
    for i in range(n[0]):
      for j in range(n[1]):
        for k in range(n[2]):
          p=lo+(np.array([i,j,k])+0.5)*step;best=th;col=0
          for P,c in tris:
            if np.all(p>=P.min(0)-th) and np.all(p<=P.max(0)+th):
              d=pt_tri(p,*P)
              if d<=best: best=d;col=c
          if col and jn=='jnt_chest':
            wp=(W[jn]@np.array([*p,1]))[:3]
            if wp[1]>85.5 and wp[2]>0: col=BROWN  # the shirt under his chin, over the bib's top (Allebale's picture)
          G[i,j,k]=col
    out.append((jn,lo,n,G))
    print(jn,n,(G>0).sum())
with open('/home/claude/christmas-additions/src/retro_clothes_cells.h','w') as f:
    f.write("// The retro suit's clothes: Mario's own shirt and trousers, overalls' bib and shoes (ma_mdl1's _mat_head, (2), (3), (4), at\n// rest) as blocks %.1f wide, made by a script (tools: the game's model, its joints composed Rz Ry Rx): one grid for each joint\n// the cloth hangs on most, in that joint's own frame (at, x, y, z: so intoFrame leaves it as it is); a block where cloth passes\n// near its middle, 1 red (trousers, bib), 2 brown (shirt: arms, shoulders, under his chin; shoes). Cells x, then y, then z.\n"%step)
    f.write('struct RetroPiece { const char* joint; float lo[3]; int n[3]; const char* cells; float at[3], x[3], y[3], z[3]; };\nstatic const float kRetroStep = %.2ff;\n'%step)
    for idx,(jn,lo,n,G) in enumerate(out):
        s2=''.join(str(v) for v in G.reshape(-1))
        f.write('static const char kRetroCells%d[] =\n'%idx)
        for a in range(0,len(s2),100): f.write('    "%s"\n'%s2[a:a+100])
        f.write(';\n')
    f.write('static const RetroPiece kRetroPieces[] = {\n')
    for idx,(jn,lo,n,G) in enumerate(out):
        f.write('    {"%s", {%.3ff, %.3ff, %.3ff}, {%d, %d, %d}, kRetroCells%d, {0, 0, 0}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}},\n'%(jn,lo[0],lo[1],lo[2],n[0],n[1],n[2],idx))
    f.write('};\n')
