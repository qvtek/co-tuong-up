import json,glob,sys
from collections import defaultdict
s=defaultdict(list)
for pat in sys.argv[1:]:
  for f in glob.glob(pat):
    for l in open(f):
      for k,v in json.loads(l).items(): s[k].append(v)
for k,v in sorted(s.items(),key=lambda kv:-(kv[1].count(1)+kv[1].count(0)/2)/len(kv[1])):
  n=len(v); w=v.count(1); d=v.count(0); sc=(w+d/2)/n; print(f'{k:6} n={n:3} W{w} D{d} L{v.count(-1)} score {sc:.2f} ±{(sc*(1-sc)/n)**.5:.2f}')
