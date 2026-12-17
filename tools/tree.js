// Build a deep-analysis opening table. usage: node tree.js <stage> <part> <nparts>
// stage 0: start position; stage 1: red's top moves x reveals; stage 2: black's top replies x reveals.
const fs=require('fs'), think=require('./eng.js'), C=require('./common.js');
const [stage,part,np]=process.argv.slice(2).map(Number);
const TIME=[60000,25000,12000][stage];
const load=f=>fs.existsSync(f)?JSON.parse(fs.readFileSync(f)):{};
const mirSq=i=>((i/9)|0)*9+8-(i%9), mirM=m=>(mirSq(m>>7)<<7)|mirSq(m&127);
const keyOf=(B,side)=>B.join(',')+(side?'b':'r');
function children(pos,margin,maxN){
  const best=pos.lines[0].v, out=[], seen=new Set(); let nm=0;
  for(const l of pos.lines){
    if(l.v<best-margin||nm>=maxN)break;
    const f=l.m>>7,t=l.m&127;
    if(seen.has(l.m))continue; seen.add(l.m); seen.add(mirM(l.m)); // one of each mirror pair
    const p=pos.B[f]; nm++;
    if((p&15)<10){const B=pos.B.slice(); B[t]=p; B[f]=0; out.push({B,side:1-pos.side}); continue;}
    const pl=C.pool(pos.B,pos.side,{});
    for(let ty=2;ty<=7;ty++){ if(!pl[ty])continue;
      const B=pos.B.slice(); B[t]=(p&16)|ty; B[f]=0; out.push({B,side:1-pos.side}); }
  }
  return out;
}
let todo=[];
if(stage===0)todo=[{B:C.startBoard(),side:0}];
else{
  const prev=load(`stage${stage-1}.json`);
  for(const k in prev)todo.push(...children(prev[k],stage===1?15:4,stage===1?3:2));
}
todo=todo.filter((_,i)=>i%np===part);
const out={}; let n=0;
for(const pos of todo){
  const r=C.analyze(think,pos.B,pos.side,TIME);
  out[keyOf(pos.B,pos.side)]={B:pos.B,side:pos.side,depth:r.depth,lines:r.lines.slice(0,8)};
  fs.writeFileSync(`stage${stage}_${part}.json`,JSON.stringify(out));
  console.log(`stage ${stage} part ${part}: ${++n}/${todo.length} depth ${r.depth}`);
}
