# Tách engine trong index.html ra thành module Node: python3 tools/extract_engine.py index.html tools/eng.js
import sys
s=open(sys.argv[1],encoding='utf-8').read()
a=s.index('id="engineSrc">')+len('id="engineSrc">'); b=s.index('</script>',a)
open(sys.argv[2],'w',encoding='utf-8').write(s[a:b].replace("onmessage=e=>","module.exports=think;//"))
