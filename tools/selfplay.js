// Hai bản engine đánh với nhau theo luật cờ úp, lật quân tự động: node selfplay.js A.js B.js <số ván> <ms mỗi nước> <seed>
// Ván chẵn A cầm Đỏ, ván lẻ đổi màu cùng bộ xáo quân. In ra {w,l,d} tính cho A.
const K=1,A=2,E=3,H=4,R=5,C=6,P=7;
const [,,PA,PB,NG,MS,SEED]=process.argv;
let seed=+SEED||1; const rand=()=>{seed=(seed*1103515245+12345)&0x7fffffff; return seed/0x80000000;};
const eA=require(require('path').resolve(PA)), eB=require(require('path').resolve(PB));
const BVAL=[0,0,22,24,40,90,45,10], FULL=[2,2,3,3,4,4,5,5,6,6,7,7,7,7,7];
const on=(r,c)=>r>=0&&r<10&&c>=0&&c<9, inPal=(s,r,c)=>c>=3&&c<=5&&(s===0?r>=7:r<=2), own=(s,r)=>s===0?r>=5:r<=4;
// board: array of {c,t,o,hid} or null
function start(){const b=new Array(90).fill(null),back=[R,H,E,A,K,A,E,H,R];
 for(const s of[0,1]){const br=s?0:9,cr=s?2:7,pr=s?3:6; const sq=[];
  back.forEach((t,c)=>{b[br*9+c]={c:s,o:t,t,hid:t!==K}; if(t!==K)sq.push(br*9+c);});
  [1,7].forEach(c=>{b[cr*9+c]={c:s,o:C,t:C,hid:true};sq.push(cr*9+c);}); [0,2,4,6,8].forEach(c=>{b[pr*9+c]={c:s,o:P,t:P,hid:true};sq.push(pr*9+c);});
  const ts=FULL.slice(); for(let i=ts.length-1;i>0;i--){const j=(rand()*(i+1))|0;[ts[i],ts[j]]=[ts[j],ts[i]];} sq.forEach((q,i)=>b[q].t=ts[i]);}
 return b;}
const mvT=p=>p.hid?p.o:p.t;
function pseudo(b,s){const out=[];
 for(let i=0;i<90;i++){const p=b[i]; if(!p||p.c!==s)continue; const t=mvT(p),r=(i/9)|0,c=i%9,fr=!p.hid;
  const add=(tr,tc)=>{const q=b[tr*9+tc]; if(q&&q.c===s)return; out.push((i<<7)|(tr*9+tc));};
  const D4=[[1,0],[-1,0],[0,1],[0,-1]],DG=[[1,1],[1,-1],[-1,1],[-1,-1]];
  if(t===K)for(const[a,d]of D4){if(on(r+a,c+d)&&inPal(s,r+a,c+d))add(r+a,c+d);}
  if(t===A)for(const[a,d]of DG){if(on(r+a,c+d)&&(fr||inPal(s,r+a,c+d)))add(r+a,c+d);}
  if(t===E)for(const[a,d]of DG){const tr=r+2*a,tc=c+2*d; if(on(tr,tc)&&!b[(r+a)*9+c+d]&&(fr||own(s,tr)))add(tr,tc);}
  if(t===H)for(const[a,d]of[[-2,-1],[-2,1],[2,-1],[2,1],[-1,-2],[1,-2],[-1,2],[1,2]]){const tr=r+a,tc=c+d; if(!on(tr,tc))continue; const lr=Math.abs(a)===2?r+a/2:r,lc=Math.abs(a)===2?c:c+d/2; if(!b[lr*9+lc])add(tr,tc);}
  if(t===R||t===C)for(const[a,d]of D4){let tr=r+a,tc=c+d,scr=false; while(on(tr,tc)){const q=b[tr*9+tc];
    if(t===R){if(q){if(q.c!==s)add(tr,tc);break;} add(tr,tc);}
    else{if(!scr){if(q)scr=true; else add(tr,tc);} else if(q){if(q.c!==s)add(tr,tc);break;}} tr+=a;tc+=d;}}
  if(t===P){const f=s===0?-1:1; if(on(r+f,c))add(r+f,c); if(!own(s,r)){if(c>0)add(r,c-1); if(c<8)add(r,c+1);}}}
 return out;}
function kingAt(b,s){return b.findIndex(p=>p&&p.c===s&&p.t===K&&!p.hid);}
function inCheck(b,s){const k=kingAt(b,s); if(k<0)return false; return pseudo(b,1-s).some(m=>(m&127)===k)||flying(b);}
function flying(b){const a=kingAt(b,0),c=kingAt(b,1); if(a<0||c<0||a%9!==c%9)return false; for(let i=c+9;i<a;i+=9)if(b[i])return false; return true;}
function doMove(b,m){const nb=b.slice(); const p=nb[m>>7]; nb[m&127]={...p,hid:false}; nb[m>>7]=null; return nb;}
function legal(b,s){return pseudo(b,s).filter(m=>!inCheck(doMove(b,m),s));}
const enc=b=>b.map(p=>!p?0:(p.c?16:0)|(p.hid?8+p.o:p.t));
function poolFor(b,cap,col,viewer){const a=[0,0,0,0,0,0,0,0]; FULL.forEach(t=>a[t]++);
 b.forEach(p=>{if(p&&p.c===col&&!p.hid&&p.t!==K)a[p.t]--;}); cap[col].forEach(x=>{if(!x.hid||viewer!==col)a[x.t]--;}); return a;}
function play(red,black){let b=start(),turn=0; const cap=[[],[]]; let pos=[]; const ent=()=>({k:enc(b).join(',')+turn,b:enc(b),chk:inCheck(b,turn)}); pos.push(ent());
 for(let ply=0;ply<300;ply++){
  const lg=legal(b,turn); if(!lg.length)return 1-turn;
  const pl=[0,1].map(c=>poolFor(b,cap,c,turn)); const hv=pl.map(a=>{let n=0,s=0;a.forEach((c,t)=>{n+=c;s+=c*BVAL[t];});return n?s/n:0;});
  global.postMessage=()=>{};
  const eng=turn===0?red:black;
  const r=eng({id:1,board:enc(b),hist:pos.slice(-400).map(e=>({b:e.b,chk:e.chk})),choose:false,side:turn,ply,pool:pl,hv,time:+MS,maxDepth:60,noise:0});
  let m=r.m; if(!lg.includes(m)){console.error('illegal',m,eng===eA?'A':'B',JSON.stringify(enc(b)),turn,r.depth);return 1-turn;}
  const p=b[m>>7],q=b[m&127]; if(q)cap[q.c].push({t:q.t,hid:q.hid});
  b=doMove(b,m); turn=1-turn; if(q||p.hid)pos=[]; const pe=ent(); pos.push(pe);
    const idx=[]; pos.forEach((e,i)=>{if(e.k===pe.k)idx.push(i);});
  if(idx.length>=3){const last=pos.length-1,first=idx[idx.length-3]; let ma=true,oa=true;
   for(let i=first+1;i<=last;i++){if((last-i)%2===0){if(!pos[i].chk)ma=false;}else{if(!pos[i].chk)oa=false;}}
   if(ma&&!oa)return turn; if(oa&&!ma)return 1-turn; if(idx.length>=5)return -1;}
 }
 return -1;}
let w=0,l=0,d=0; const s0=seed;
for(let g=0;g<+NG;g++){seed=s0*1000+(g>>1); const aRed=(g&1)===0; const res=aRed?play(eA,eB):play(eB,eA);
 if(res<0)d++; else if((res===0)===aRed)w++; else l++;}
console.log(JSON.stringify({w,l,d}));
