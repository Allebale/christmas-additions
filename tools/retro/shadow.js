// Mario's clothes (ma_mdl1 shirt/trousers, bib, shoes) at rest with per-vertex joint weights, for the classic retro suit
const fs=require('fs');const A=require('/home/claude/sms-launcher-extended-world-editor/src/archive.js');
const J=require('/home/claude/sms-launcher-extended-world-editor/src/j3d.js'),LM=require('/home/claude/sms-launcher-extended-world-editor/src/level-model.js');
const m=A.rarc(fs.readFileSync('/mnt/user-data/uploads/813e62fc-mario.szs'));const model=J.parseBmd(m.get('bmd/ma_mdl1.bmd'));
const draw=LM.restPose(model);
const want={0:'eyeL',1:'eyeR',2:'clothes',3:'mouth',5:'shoeR',6:'shoeL',7:'gloveA',8:'gloveB',9:'cap',10:'face'}; // (all of him but his other, cyan shirt)
const verts=[],tris=[];
for(const shape of model.shapes){const mat=shape.material;if(!(mat in want))continue;
 const base=verts.length;
 for(let k=0;k<shape.drawIndex.length;k++){const d=shape.drawIndex[k];const M=draw[d];const o=k*3;const x=shape.position[o],y=shape.position[o+1],z=shape.position[o+2];
  const p=[M[0]*x+M[4]*y+M[8]*z+M[12],M[1]*x+M[5]*y+M[9]*z+M[13],M[2]*x+M[6]*y+M[10]*z+M[14]];
  const e=model.draw[d];let jw={};if(!e.weighted)jw[e.index]=1;else for(const w of model.envelopes[e.index])jw[w.joint]=(jw[w.joint]||0)+w.weight;
  const tex=model.textures[model.materials[mat].textures[0]];const u=shape.uv[k*2],vv=shape.uv[k*2+1];const tx=Math.floor((((u%1)+1)%1)*tex.width),ty=Math.floor((((vv%1)+1)%1)*tex.height),to=(ty*tex.width+tx)*4;
  verts.push({c:[tex.rgba[to],tex.rgba[to+1],tex.rgba[to+2]],p,w:Object.entries(jw).map(([j,w])=>[model.joints[+j].name,w])});}
 for(let t=0;t<shape.index.length;t+=3){const ids=[shape.index[t],shape.index[t+1],shape.index[t+2]].map(i=>i+base);
  const acc={};for(const i of ids)for(const [j,w] of verts[i].w)acc[j]=(acc[j]||0)+w;
  const best=Object.entries(acc).sort((a,b)=>b[1]-a[1])[0][0];
  const tex=model.textures[model.materials[mat].textures[0]];let u=0,vv=0;for(const i of [shape.index[t],shape.index[t+1],shape.index[t+2]]){u+=shape.uv[i*2]/3;vv+=shape.uv[i*2+1]/3;}
  const tx=Math.floor((((u%1)+1)%1)*tex.width),ty=Math.floor((((vv%1)+1)%1)*tex.height),to=(ty*tex.width+tx)*4;
  tris.push({mat:want[mat],joint:best,v:ids,c:[tex.rgba[to],tex.rgba[to+1],tex.rgba[to+2]]});}}
fs.writeFileSync('shadow.json',JSON.stringify({verts,tris}));
console.log(verts.length,tris.length, Math.max(...verts.map(v=>v.w.length)));
