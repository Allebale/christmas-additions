const fs=require('fs');const A=require('/home/claude/sms-launcher-extended-world-editor/src/archive.js');
const J=require('/home/claude/sms-launcher-extended-world-editor/src/j3d.js'),LM=require('/home/claude/sms-launcher-extended-world-editor/src/level-model.js');
const m=A.rarc(fs.readFileSync('/mnt/user-data/uploads/813e62fc-mario.szs'));const model=J.parseBmd(m.get('bmd/ma_mdl1.bmd'));
const draw=LM.restPose(model);const out=[];
const want={2:'shirt',4:'bib',5:'shoeR',6:'shoeL',7:'gloveA',8:'gloveB'};
for(const shape of model.shapes){const mat=shape.material;if(!(mat in want))continue;
 const P=[],Jn=[];
 for(let k=0;k<shape.drawIndex.length;k++){const d=shape.drawIndex[k];const M=draw[d];const o=k*3;const x=shape.position[o],y=shape.position[o+1],z=shape.position[o+2];
  P.push([M[0]*x+M[4]*y+M[8]*z+M[12],M[1]*x+M[5]*y+M[9]*z+M[13],M[2]*x+M[6]*y+M[10]*z+M[14]]);
  const e=model.draw[d];let jw={};if(!e.weighted)jw[e.index]=1;else for(const w of model.envelopes[e.index])jw[w.joint]=(jw[w.joint]||0)+w.weight;Jn.push(jw);}
 for(let t=0;t<shape.index.length;t+=3){const ids=[shape.index[t],shape.index[t+1],shape.index[t+2]];const acc={};
  for(const i of ids)for(const [j,w] of Object.entries(Jn[i]))acc[j]=(acc[j]||0)+w;
  const best=+Object.entries(acc).sort((a,b)=>b[1]-a[1])[0][0];
  out.push({mat:want[mat],joint:model.joints[best].name,p:ids.map(i=>P[i])});}}
fs.writeFileSync('clothes.json',JSON.stringify(out));
const c={};for(const t of out){const k=t.mat+' '+t.joint;c[k]=(c[k]||0)+1}console.log(c);
