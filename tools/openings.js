// Engine match: node match.js A.js B.js <ms per move> <seconds> <out.jsonl>
const fs=require('fs');
const [fa,fb,msS,secS,OUT]=process.argv.slice(2);
const E={A:require('./'+fa),B:require('./'+fb)}, MS=+msS, LIMIT=+secS*1000;
const TI={k:1,a:2,e:3,h:4,r:5,c:6,p:7}, FULLT=[5,5,4,4,3,3,2,2,6,6,7,7,7,7,7], BVAL=[0,0,22,24,40,90,45,10];
const shuffle=a=>{for(let i=a.length-1;i>0;i--){const j=Math.floor(Math.random()*(i+1));[a[i],a[j]]=[a[j],a[i]];}return a;};
function deal(){const B=new Array(90).fill(0), real=new Array(90).fill(0), back=['r','h','e','a','k','a','e','h','r'];
 for(const s of [0,1]){const br=s?0:9,cr=s?2:7,pr=s?3:6,sb=s?16:0,slots=[];
  back.forEach((t,c)=>{if(t==='k')B[br*9+c]=sb|1; else slots.push([br*9+c,t]);});
  slots.push([cr*9+1,'c'],[cr*9+7,'c']); [0,2,4,6,8].forEach(c=>slots.push([pr*9+c,'p']));
  const ids=shuffle(FULLT.slice()); slots.forEach(([i,o],k)=>{B[i]=sb|(8+TI[o]); real[i]=ids[k];});}
 return {B,real};}
function pool(g,col,viewer){const a=[0,0,0,0,0,0,0,0]; FULLT.forEach(t=>a[t]++);
 for(const p of g.B)if(p&&(p>>4)===col){const k=p&15; if(k>=2&&k<=7)a[k]--;}
 for(const x of g.cap[col])if(!x.hid||viewer!==col)a[x.t]--; return a;}
const hv=a=>{let n=0,s=0;a.forEach((c,t)=>{n+=c;s+=c*BVAL[t];});return n?s/n:0;};
function material(g){let s=0; g.B.forEach((p,i)=>{if(!p)return; const k=p&15; const t=k>=10?g.real[i]:k; if(t===1)return; s+=((p>>4)?-1:1)*BVAL[t];}); return s;}
function play(d0,redEng,first){
  const g={B:d0.B.slice(),real:d0.real.slice(),cap:[[],[]]}; let side=0,ply=0,streak=0,last=0;
  const hist=[];
  while(true){
    const eng=E[side===0?redEng:(redEng==='A'?'B':'A')];
    const pl=[pool(g,0,side),pool(g,1,side)];
    hist.push({b:g.B.slice(),chk:false});
    const r=(ply===0&&first)?{m:first}:eng({board:g.B.slice(),hist:hist.slice(-200),side,ply,pool:pl,hv:pl.map(hv),choose:false,time:MS,maxDepth:60,noise:0});
    if(r.m<0)return side===0?-1:1;
    const f=r.m>>7,t=r.m&127,p=g.B[f],q=g.B[t];
    if(q){const qk=q&15; if(qk===1)return side===0?1:-1; g.cap[q>>4].push(qk>=10?{t:g.real[t],hid:true}:{t:qk,hid:false});}
    g.B[t]=(p&15)>=10?((p&16)|g.real[f]):p; g.B[f]=0; g.real[t]=0; g.real[f]=0;
    side=1-side; ply++;
    const mat=material(g), sg=mat>=90?1:mat<=-90?-1:0;
    if(sg&&sg===last){if(++streak>=6)return sg;} else streak=sg?1:0; last=sg;
    if(ply>=220)return mat>30?1:mat<-30?-1:0;
  }
}
const OPEN={phao4:64<<7|28, tot7:56<<7|47, tot5:58<<7|49, tot3:60<<7|51, phao3:64<<7|37};
const t0=Date.now(); let n=0;
while(Date.now()-t0<LIMIT){
  const d0=deal(); const row={};
  for(const k in OPEN)row[k]=play(d0,'A',OPEN[k]);
  fs.appendFileSync(OUT,JSON.stringify(row)+'\n'); console.log('deals',++n);
}
