import json,sys,collections
for s in sys.argv[1:]:
 a=list(map(json.loads,open(s)))
 g=collections.defaultdict(list)
 for x in a:g[x['n'],x['m']].append(x)
 g['all']=a
 for k,v in g.items():
  b,c=[sum(x[t]['cpu']for x in v)for t in ['0','1']]
  print(s,k,len(v),round(b),round(c),round(b/c,3),sum(x['0']['directTrials']for x in v),sum(x['1']['directTrials']for x in v))
