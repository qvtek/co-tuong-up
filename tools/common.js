const TI={k:1,a:2,e:3,h:4,r:5,c:6,p:7}, BVAL=[0,0,22,24,40,90,45,10], FULLT=[5,5,4,4,3,3,2,2,6,6,7,7,7,7,7];
function startBoard(){const B=new Array(90).fill(0), back=['r','h','e','a','k','a','e','h','r'];
 for(const s of [0,1]){const br=s?0:9,cr=s?2:7,pr=s?3:6,sb=s?16:0;
  back.forEach((t,c)=>B[br*9+c]=sb|(t==='k'?1:8+TI[t])); [1,7].forEach(c=>B[cr*9+c]=sb|14); [0,2,4,6,8].forEach(c=>B[pr*9+c]=sb|15);}
 return B;}
function pool(B,col,capKnown){const a=[0,0,0,0,0,0,0,0]; FULLT.forEach(t=>a[t]++);
 for(const p of B) if(p&&(p>>4)===col){const k=p&15; if(k>=2&&k<=7)a[k]--;}
 for(const t of (capKnown[col]||[])) a[t]--; return a;}
function hv(a){let n=0,s=0;a.forEach((c,t)=>{n+=c;s+=c*BVAL[t];});return n?s/n:0;}
function analyze(think,B,side,ms,capKnown={}){let last=null; global.postMessage=m=>{last=m};
 const pl=[pool(B,0,capKnown),pool(B,1,capKnown)];
 const r=think({id:1,board:B.slice(),hist:[],side,ply:0,pool:pl,hv:pl.map(hv),choose:false,analyze:true,multi:200,time:ms,maxDepth:60,noise:0});
 return {depth:last?last.depth:0,lines:last?last.lines.map(l=>({m:l.m,v:l.v})):[{m:r.m,v:r.score}]};}
module.exports={TI,startBoard,pool,hv,analyze};
