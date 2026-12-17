const fs=require('fs'); const st=process.argv[2]; const out={};
for(const f of fs.readdirSync('.'))if(f.startsWith(`stage${st}_`))Object.assign(out,JSON.parse(fs.readFileSync(f)));
fs.writeFileSync(`stage${st}.json`,JSON.stringify(out)); console.log('stage',st,Object.keys(out).length,'positions');
