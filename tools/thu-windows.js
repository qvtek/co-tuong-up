// Cài bản Windows bằng file Setup rồi bấm thử, chạy trên Windows: node tools/thu-windows.js <file Setup> <thư mục ảnh>
// Cần gói playwright-core. Nối vào WebView2 của app qua cổng gỡ lỗi.
const {chromium}=require('playwright-core'),{spawn,spawnSync}=require('child_process'),path=require('path'),fs=require('fs');
const setup=path.resolve(process.argv[2]), shots=path.resolve(process.argv[3]); fs.mkdirSync(shots,{recursive:true});
const dir='C:\\Thử cờ của Quyên\\Co Tuong Up', exe=path.join(dir,'co-tuong-up.exe'), PORT=9334; // thư mục có dấu và khoảng trắng, như tên người dùng Việt
let bad=0; const ok=(name,c,x)=>{if(!c)bad++; console.log(c?'ĐẬU':'RỚT',name,x===undefined?'':'| '+x);};
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const until=async(f,ms=15000)=>{for(const t=Date.now();Date.now()-t<ms;await sleep(200))if(await f())return true; return false;};
const procs=n=>spawnSync('tasklist',['/FO','CSV','/NH']).stdout.toString().split('\n').filter(l=>l.toLowerCase().startsWith('"'+n)).map(l=>l.split('","')[0].slice(1)+' '+l.split('","')[1]);
const eng=()=>procs('cotuongup-pikafish');
const install=()=>spawnSync(setup,['/S','/D='+dir],{windowsVerbatimArguments:true,timeout:120000}).status;
const ARGS=`--remote-debugging-port=${PORT} --use-fake-ui-for-media-stream`;
const ps=c=>spawnSync('powershell',['-NoProfile','-Command','[Console]::OutputEncoding=[Text.Encoding]::UTF8; '+c]).stdout.toString();
// WebView2 bỏ qua biến môi trường khi app chạy bằng quyền quản trị (máy của Actions), nên ghi thêm vào registry
for(const k of ['HKLM','HKCU'])spawnSync('reg',['add',k+'\\Software\\Policies\\Microsoft\\Edge\\WebView2\\AdditionalBrowserArguments','/v','co-tuong-up.exe','/t','REG_SZ','/d',ARGS,'/f']);
let limited=false;
async function open(){
  const err=fs.openSync(path.join(shots,'app.log'),'a');
  const env={...process.env,RUST_BACKTRACE:'1',WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS:ARGS}; let b,why;
  const join=()=>until(async()=>{try{b=b||await chromium.connectOverCDP('http://127.0.0.1:'+PORT); return b.contexts()[0].pages().length>0;}catch(e){why=e.message; return false;}},20000);
  if(!limited){spawn(exe,[],{detached:true,stdio:['ignore',err,err],env}).unref(); await join();}
  if(!b){ // thử lại bằng quyền thường
    if(!limited){console.log('quyền quản trị: không nối được, chuyển qua quyền thường'); limited=true; spawnSync('taskkill',['/F','/IM','co-tuong-up.exe']); await sleep(2000);}
    const r=spawnSync('runas',['/trustlevel:0x20000',`"\\"${exe}\\""`],{windowsVerbatimArguments:true,env}); console.log('runas:',r.status,String(r.stdout).trim()); await join();
  }
  if(!b){
    console.log('app:',procs('co-tuong-up').join()||'không chạy','| engine:',eng().join()||'không chạy','| lỗi nối:',String(why).slice(0,300));
    console.log('app.log:',fs.readFileSync(path.join(shots,'app.log'),'utf8').slice(0,3000));
    console.log(ps("Get-CimInstance Win32_Process -Filter \"name='msedgewebview2.exe'\" | select -First 2 | % { $_.CommandLine }; Get-NetTCPConnection -State Listen | ? LocalPort -eq "+PORT+" | ft -a; Get-WinEvent -FilterHashtable @{LogName='Application';StartTime=(Get-Date).AddMinutes(-3)} -ErrorAction SilentlyContinue | select -First 5 | fl TimeCreated,ProviderName,Message"));
    throw new Error('không nối được vào WebView2');
  }
  const p=b.contexts()[0].pages()[0]; p.on('pageerror',e=>ok('lỗi trang',false,e.message)); p.setDefaultTimeout(15000); await p.waitForSelector('#board'); return {b,p};
}
const mv=p=>p.evaluate(()=>document.querySelectorAll('#log .mvc').length);
async function tap(p,u){const c='abcdefghi'.indexOf(u[0]), r=9-u[1]; const [x,y]=await p.evaluate(([r,c])=>{const s=document.getElementById('board'),q=s.createSVGPoint(); q.x=40+c*60; q.y=40+r*60; const t=q.matrixTransform(s.getScreenCTM()); return [t.x,t.y];},[r,c]); await p.mouse.click(x,y);}
(async()=>{
  ok('cài bằng file Setup',install()===0&&fs.existsSync(exe),fs.existsSync(dir)?fs.readdirSync(dir).join(', '):'không có thư mục');
  let {b,p}=await open();
  const inv=(c,a)=>p.evaluate(([c,a])=>window.__TAURI__.core.invoke(c,a),[c,a||{}]);
  ok('nối được vào vỏ app',await inv('engine_threads')>0,`${await inv('engine_threads')} nhân, bản ${await inv('app_build')}`);
  await tap(p,'e0'); await tap(p,'e1'); /* nước dở, không có trong sổ nên máy phải tính */ ok('máy trả nước',await until(async()=>await mv(p)===2)); ok('đúng một Pikafish',eng().length===1,eng().join());
  await p.click('#tbAn'); ok('phân tích 3 nước bằng Pikafish',await until(()=>p.evaluate(()=>document.querySelectorAll('#anLines li').length===3&&/Pikafish/.test(document.getElementById('anInfo').textContent))),await p.evaluate(()=>document.getElementById('anInfo').textContent)); await p.screenshot({path:path.join(shots,'choi.png')}); await p.click('#tbAn');
  const old=eng()[0]; spawnSync('taskkill',['/F','/IM',old.split(' ')[0]]); await sleep(500); await p.click('#tbHint');
  ok('Pikafish chết thì mở lại, đi tiếp',await until(async()=>await mv(p)===4)&&eng().length===1&&eng()[0]!==old,old+' -> '+eng());
  await p.reload(); await p.waitForSelector('#board'); await sleep(1500); await tap(p,'e0'); await tap(p,'e1'); ok('mở lại trang vẫn đánh được, không dư engine',await until(async()=>await mv(p)===2)&&eng().length<=1,eng().join());

  // nút Quét: chụp màn hình (tự đồng ý hộp hỏi), phải ra ảnh có nội dung
  await p.evaluate(()=>{const f=navigator.mediaDevices.getDisplayMedia.bind(navigator.mediaDevices); navigator.mediaDevices.getDisplayMedia=async o=>{try{return await f(o);}catch(e){window._err=e.name+': '+e.message; throw e;}};});
  await p.click('#tbShot');
  const got=await until(()=>p.evaluate(()=>{const s=document.getElementById('snap'),c=document.getElementById('snapCv'); return !s.hidden&&c.width>300;}));
  ok('Quét chụp được màn hình',got,await p.evaluate(()=>window._err||document.getElementById('snapCv').width+'x'+document.getElementById('snapCv').height)); await p.screenshot({path:path.join(shots,'quet.png')});

  spawnSync('taskkill',['/IM','co-tuong-up.exe']); // như bấm nút X
  ok('đóng app thì engine tắt',await until(()=>!procs('co-tuong-up').length&&!eng().length,8000),[...procs('co-tuong-up'),...eng()].join()); await b.close().catch(()=>{});

  ({b,p}=await open()); await tap(p,'e0'); await tap(p,'e1'); await until(async()=>await mv(p)===2); await until(()=>eng().length===1);
  const one=eng().length; ok('cài đè lúc app đang mở',install()===0,`engine trước ${one}, sau ${eng().length}`); await b.close().catch(()=>{});
  ok('cài đè thì app cũ và engine cũ tắt',await until(()=>!procs('co-tuong-up').length&&!eng().length,8000));

  ({b,p}=await open()); await tap(p,'e0'); await tap(p,'e1'); ok('cài đè xong mở lên đánh được',await until(async()=>await mv(p)===2)); await until(()=>eng().length===1);
  spawnSync('taskkill',['/F','/IM','co-tuong-up.exe']); ok('app bị tắt ngang thì engine tự tắt',one===1&&await until(()=>!eng().length,8000),eng().join()); await b.close().catch(()=>{});
  console.log(bad?`${bad} chỗ rớt`:'Đậu hết'); process.exit(bad?1:0);
})().catch(e=>{console.error('RỚT',e); process.exit(1);});
