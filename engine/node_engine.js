// Node wrapper around the C++ command-line engine, with the same think(d) call as the JavaScript
// engine extracted by tools/extract_engine.py. Progress lines go to global.postMessage like in a worker.
// CTU_BIN picks the binary (default: build/ctu-engine next to this file).
const {execFileSync}=require('child_process'), path=require('path');
const BIN=process.env.CTU_BIN||path.join(__dirname,'build','ctu-engine');
function think(d){
  if(process.env.CTU_THREADS&&!d.threads)d={...d,threads:+process.env.CTU_THREADS};
  const out=execFileSync(BIN,[],{input:JSON.stringify(d)+'\n',maxBuffer:64<<20}).toString().trim().split('\n').map(l=>JSON.parse(l));
  for(const m of out) if(m.info&&typeof postMessage==='function')postMessage(m);
  const r=out[out.length-1]; delete r.id; return r;
}
module.exports=think;
