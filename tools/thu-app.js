// Bấm thử trang như đang chạy trong app Android, với Pikafish và engine C++ thật:
// node tools/thu-app.js <PikaJieQi> <engine/build/ctu-engine> [thư mục ảnh]
const {chromium}=require('playwright'),{spawn}=require('child_process'),path=require('path'),fs=require('fs');
const [,,PIKA,CTU,SHOTS]=process.argv; if(SHOTS)fs.mkdirSync(SHOTS,{recursive:true});
let bad=0; const ok=(n,c,x)=>{if(!c)bad++; console.log(c?'ĐẬU':'RỚT',n,x===undefined?'':'| '+x);};
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
// trang giấu biến trong một hàm: bài thử dùng bản sao có thêm __t để nhìn vào trong
const PAGE=path.join(require('os').tmpdir(),'thu-app-'+process.pid+'.html');
{const h=fs.readFileSync(path.resolve(__dirname,'../index.html'),'utf8'), i=h.lastIndexOf('})();',h.lastIndexOf('</script>')); if(i<0)throw 1; fs.writeFileSync(PAGE,h.slice(0,i)+';window.__t=s=>eval(s);\n'+h.slice(i)); process.on('exit',()=>fs.unlinkSync(PAGE));}
const until=async(f,ms=12000)=>{for(const t=Date.now();Date.now()-t<ms;await sleep(80))if(await f())return true; return false;};
async function open(br,mode,cfg={}){ // mode: ok | thieu (không có file Pikafish) | treo (Pikafish im re)
  const p=await br.newPage({viewport:{width:393,height:800}}), S={p,sent:[],ctu:[],pk:null,starts:0};
  p.on('pageerror',e=>ok('lỗi trang',false,e.message));
  const js=c=>p.evaluate(c).catch(()=>{});
  const start=()=>{S.starts++; if(S.pk){S.pk.old=true; S.pk.kill();} if(mode==='thieu'){js('window.__uciExit()'); return;}
    const k=S.pk=spawn(PIKA); let b=''; k.stdin.on('error',()=>{}); k.stdout.on('data',d=>{b+=d; const l=b.split('\n'); b=l.pop(); if(!k.old&&mode!=='treo')js(`window.__uci(${JSON.stringify(l)})`);}); k.on('exit',()=>{if(!k.old)js('window.__uciExit()');});};
  await p.exposeFunction('_start',start); await p.exposeFunction('_send',l=>{S.sent.push(l); S.pk&&S.pk.stdin.write(l+'\n');});
  await p.exposeFunction('_post',(ch,r)=>{S.ctu.push(JSON.parse(r)); const c=spawn(CTU); let b=''; c.stdout.on('data',d=>{b+=d; const l=b.split('\n'); b=l.pop(); l.filter(Boolean).forEach(x=>js(`window.__ctuEngine(${ch},${x})`));}); c.stdin.end(r+'\n');});
  await p.addInitScript(c=>{window.CtuNative={post:(a,b)=>{_post(a,b);},stop(){},threads:()=>4,build:()=>0,open(){},speak(){},pikaStart:()=>{_start();},pikaSend:l=>{_send(l);}};
    localStorage.setItem('ctu-sound','off'); localStorage.setItem('ctu-cfg',JSON.stringify(c));},{ai:'b',level:3,time:'1',anTime:5,reveal:'auto',...cfg});
  await p.goto('file://'+PAGE); await p.waitForSelector('#board');
  S.ev=x=>p.evaluate(x=>__t(x),x); S.n=()=>S.ev('G.log.length'); S.moved=(k,ms)=>until(async()=>await S.n()>=k,ms);
  S.tap=async u=>{for(const q of[u.slice(0,2),u.slice(2)]){const [x,y]=await S.ev(`(()=>{const t=svg.createSVGPoint(); t.x=M+${'abcdefghi'.indexOf(q[0])}*S; t.y=M+${9-q[1]}*S; const r=t.matrixTransform(svg.getScreenCTM()); return [r.x,r.y];})()`); await p.mouse.click(x,y);}};
  S.go=()=>S.sent.filter(l=>l.startsWith('go')).length; S.close=async()=>{if(S.pk){S.pk.old=true;S.pk.kill();} await p.close();};
  return S;
}
(async()=>{
  const br=await chromium.launch();
  const jobs=[async()=>{
    const s=await open(br,'ok'); await s.tap('e0e1'); // nước dở, ngoài sổ khai cuộc nên engine phải tính
    ok('Khó: Pikafish trả nước',await s.moved(2)&&s.go()===1&&!s.ctu.length,s.sent.filter(l=>l.startsWith('pos')).join());
    ok('nước đầu ván lấy trong vài nước ngang nhau',s.sent.includes('setoption name MultiPV value 4'));
    await s.p.click('#tbAn'); ok('phân tích 3 nước',await until(()=>s.ev("document.querySelectorAll('#anLines li').length===3")),await s.ev("$('anEval').textContent+' | '+$('anInfo').textContent"));
    if(SHOTS)await s.p.screenshot({path:SHOTS+'/phan-tich.png'});
    const t=Date.now(), k=await s.n(); const m=await s.ev("pkUci(legal(G.B.slice(),G.turn).find(m=>!G.B[m&127]))"); await s.tap(m); await s.moved(k+2);
    ok('đang phân tích thì nước của máy chen lên trước',Date.now()-t<3500&&await s.n()===k+2,Date.now()-t+' ms');
    ok('phân tích chạy tiếp thế mới, xong đúng giờ',await until(()=>s.ev("AN.done&&AN.lines.length===3"),9000)&&!s.ctu.length); await s.p.click('#tbAn');
    s.pk.kill('SIGKILL'); await sleep(300); const k2=await s.n(); await s.p.click('#tbHint'); ok('engine chết lúc rảnh thì mở lại, đi tiếp',await s.moved(k2+2,9000)&&s.starts===2,s.starts);
    const k3=await s.n(); await s.p.click('#tbHint'); await until(()=>s.ev('!!PK.cur')); s.pk.kill('SIGKILL'); ok('engine chết giữa chừng thì engine cũ đi thay',await s.moved(k3+1)&&s.ctu.length===1);
    ok('rồi Pikafish chạy lại',await s.moved(k3+2)&&s.starts===3);
    await s.p.click('#tbMenu'); await s.p.click('#aboutBtn'); ok('mục Giới thiệu, bản quyền',(await s.ev("$('modalText').value")).includes('Pikafish')&&await s.ev("$('drawer').hidden&&!$('modal').hidden")); if(SHOTS)await s.p.screenshot({path:SHOTS+'/ban-quyen.png'}); await s.close();
  },async()=>{
    const s=await open(br,'ok',{level:1}); await s.tap('e0e1'); ok('Dễ: vẫn engine cũ',await s.moved(2)&&s.ctu.length===1&&!s.starts); await s.close();
    const c=await open(br,'ok',{reveal:'choose',level:4}); await c.tap('e0e1'); ok('Tự chọn quân: máy đi quân úp thì hiện bảng chọn',await until(async()=>await c.n()>=2||await c.ev("[...document.querySelectorAll('.picker')].some(e=>!e.hidden)"))&&c.go()===1); await c.close();
    const w=await br.newPage(); w.on('pageerror',e=>ok('lỗi trang',false,e.message)); await w.goto('file://'+PAGE); ok('bản web không dùng Pikafish',await w.evaluate(x=>__t(x),"!NATIVE&&!PK.on&&typeof Worker==='function'"));
    await w.evaluate(x=>__t(x),"cfg.level=3;cfg.time='1';cfg.ai='b';play(pkMove('e0e1'))"); ok('bản web máy vẫn trả nước',await until(()=>w.evaluate(x=>__t(x),'G.log.length>=2'))); await w.close();
  },async()=>{
    const s=await open(br,'thieu'); await s.tap('e0e1'); ok('không có Pikafish thì engine cũ đánh',await s.moved(2)&&s.ctu.length===1);
    for(let i=0;i<2;i++){const k=await s.n(); await s.p.click('#tbHint'); await s.moved(k+2);} ok('hỏng 3 lần thì thôi gọi',s.starts===3&&await s.ev('!PK.on'),await s.ev("$('engInfo').textContent")); await s.close();
    const h=await open(br,'treo'); await h.tap('e0e1'); ok('Pikafish treo thì 15 giây sau engine cũ đi thay',await h.moved(2,22000)&&h.ctu.length===1); await h.close();
  },async()=>{ // máy tự đánh hết ván: mọi thế đều phải gửi được cho Pikafish
    const s=await open(br,'ok',{ai:'none'}); let refused=0,n=0,wrong=0;
    for(let g=0;g<3&&n<330;g++){await s.ev('newGame()'); if(await s.ev("!$('modal').hidden"))await s.p.click('#modalOk');
      for(let i=0;i<150&&!await s.ev('!!G.over');i++){n++; const r=await s.ev(`new Promise(res=>{const q=engineReq(G,G.turn),pos=pkPosition(q); if(!pos)return res('từ chối '+JSON.stringify(q.board)); const w=makeWorker(); w.onmessage=e=>{const d=e.data; if(!legal(G.B.slice(),G.turn).includes(d.m))return res('nước sai '+pos); play(d.m); res('');}; w.postMessage({id:1,...q,time:30,maxDepth:60,noise:0,vary:3,varyPly:8});})`);
        if(r.startsWith('từ')){refused++; console.log(r); break;} if(r){wrong++; console.log(r); break;}}}
    ok('tự đánh nhiều ván, thế nào Pikafish cũng nhận',!refused&&!wrong&&!s.ctu.length&&n>100,n+' nước, kết quả '+await s.ev("JSON.stringify(G.over)")); await s.close();
  },async()=>{
    const s=await open(br,'ok'); const v=await s.ev(`(()=>{const q=engineReq(G,'r'),o=pkPosition(q); const a=structuredClone(q); a.board[40]=15; a.hist=[]; const b=structuredClone(q); b.pool[1]=b.pool[1].map(()=>0); const e=structuredClone(q); e.pool[0]=[0,0,3,3,3,3,3,3]; const c=structuredClone(q); c.board[4]=0; c.hist=[]; return [o,pkPosition(a),pkPosition(b),pkPosition(c),pkPosition(e)];})()`);
    ok('thế khởi đầu đúng FEN',v[0]==='position fen xxxxkxxxx/9/1x5x1/x1x1x1x1x/9/9/X1X1X1X1X/1X5X1/9/XXXXKXXXX w R2C2A2B2N2P5r2c2a2b2n2p5 0 1',v[0]); ok('quân úp sai chỗ, thiếu quân úp, dư quân úp, thiếu Tướng: để engine cũ lo',!v[1]&&!v[2]&&!v[3]&&!v[4]);
    ok('điểm quy đổi',await s.ev("pkVal('cp',100)===6&&pkVal('mate',1)===MATE-1&&pkVal('mate',-2)===-(MATE-4)&&pkVal('mate',3)===MATE-5")); await s.close();
  },async()=>{ // quét: chụp chính bàn cờ, thẳng rồi nằm ngang và xéo
    const s=await open(br,'ok',{ai:'none'}), p=s.p, dir=require('os').tmpdir(), F='x2xkxxrx/4a4/1x5n1/x3x1b1x/4R4/2N6/X1X3C1X/1X5X1/4B4/XX1AK1X1X w';
    const fen=async f=>{await s.ev("$('mPasteFen').onclick()"); await p.fill('#modalText',f); await p.click('#modalOk'); await sleep(3000);}, see=()=>s.ev("V.B.map(q=>!q?'.':q.hid?(q.c==='r'?'X':'x'):q.c==='r'?q.t.toUpperCase():q.t).join('')");
    await p.addStyleTag({content:'#board.xeo{transform:perspective(900px) rotateX(18deg) rotate(90deg) scale(.6)}'});
    for(const xeo of[false,true]){await fen(F); const want=await see(), img=path.join(dir,`up-${process.pid}-${xeo}.png`); await s.ev(`svg.classList.toggle('xeo',${xeo})`);
      const b=await p.locator('#board').boundingBox(), m=xeo?10:0; await p.screenshot({path:img,clip:{x:Math.max(0,b.x-m),y:Math.max(0,b.y-m),width:b.width+m*2,height:b.height+m*2}}); await s.ev("svg.classList.remove('xeo')");
      await fen('xxxxkxxxx/9/1x5x1/x1x1x1x1x/9/9/X1X1X1X1X/1X5X1/9/XXXXKXXXX w'); await p.setInputFiles('#scanFile',img); await p.waitForSelector('#scan:not([hidden])'); await p.click('#scanOk'); await p.waitForSelector('#scan',{state:'hidden'});
      await sleep(300); await p.click('#suDone'); await sleep(300); const got=await see(); fs.unlinkSync(img); ok(xeo?'quét bàn nằm ngang, chụp xéo':'quét bàn cờ từ ảnh',got===want,got.match(/.{9}/g).join('/'));}
    await s.close();
  }];
  await Promise.all(jobs.map(j=>j())); await br.close(); console.log(bad?bad+' chỗ rớt':'Đậu hết'); process.exit(bad?1:0);
})().catch(e=>{console.error('RỚT',e); process.exit(1);});
