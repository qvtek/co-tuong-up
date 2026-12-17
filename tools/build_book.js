// Put the deep-analysis opening table into index.html. usage: node build_book.js <index.html> stage0.json stage1.json ...
const fs=require('fs'); const [html,...files]=process.argv.slice(2);
function fnv(str){let h=0x811c9dc5;for(let i=0;i<str.length;i++){h^=str.charCodeAt(i);h=Math.imul(h,0x01000193);}return (h>>>0).toString(36);}
const mirSq=i=>((i/9)|0)*9+8-(i%9), mirM=m=>(mirSq(m>>7)<<7)|mirSq(m&127);
const book={}; let n=0;
for(const f of files){const st=JSON.parse(fs.readFileSync(f));
  for(const k in st){const p=st[k]; n++; const side=p.side?'b':'r';
    const rows=p.lines.slice(0,6).map(l=>[l.m,Math.round(l.v)]);
    book[fnv(p.B.join(',')+side)]=rows;
    const MB=new Array(90); p.B.forEach((v,i)=>MB[mirSq(i)]=v);
    const mk=fnv(MB.join(',')+side); if(!book[mk])book[mk]=rows.map(([m,v])=>[mirM(m),v]);}}
let s=fs.readFileSync(html,'utf8');
s=s.replace(/\/\*BOOK\*\/[\s\S]*?\/\*ENDBOOK\*\//,'/*BOOK*/'+JSON.stringify(book)+'/*ENDBOOK*/').replace(/\/\*BOOKN\*\/[\s\S]*?\/\*ENDBOOKN\*\//,'/*BOOKN*/'+n+'/*ENDBOOKN*/');
fs.writeFileSync(html,s); console.log({analyzed:n,keys:Object.keys(book).length,bytes:JSON.stringify(book).length});
