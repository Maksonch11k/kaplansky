import json,sys,collections
stars=json.load(open('inputs/stars.json'));limit=int(sys.argv[1])
assert 0<limit<=len(stars) and limit%64==0
for file in sys.argv[2:]:
 data=[json.loads(l) for l in open(file)];rows=[r for r in data if 'rows' in r and int(r['id'].split('-')[0])<limit//64]
 assert len(rows)==3*limit//64 and sum(len(r['rows']) for r in rows)==limit
 stats=[sum(g['mining']['values'][i] for g in rows if 'mining' in g) for i in range(32)]
 selected={x['j']:(x,r['id']) for r in rows for x in r['rows']}
 assert sorted(selected)==list(range(limit))
 for j,(x,gid) in selected.items():
  s=stars[j];assert x['i']==s['i'] and gid==str(j//64)+'-'+str(s['n'])+'x'+str(s['m'])
 print(file,'prefix',limit,'wall %.3fs cpu %.3fs startup %.3fs save %.3fs'%(tuple(sum(g[k] for g in rows)/1000 for k in ('wall','cpu','startup','save'))))
 pending=[(x['j'],x['i'],gid,x['remaining']['hash']) for x,gid in selected.values() if not x.get('done',True)]
 if any(stats):print('mining starts, calls, eligible, hits, earlier star, transformed, transformed earlier, closures filled, cuts',*(stats[k] for k in (0,1,2,3,4,6,7,14,15)))
 print('unfinished',len(pending),pending)
 assert all(x['calls']>=1 and x['tests']>=1 for x,g in selected.values())
 print('size   stars calls joint stopped    nodes    probes    work+save(ms)')
 for n in (6,7,8,None):
  a=[x for j,(x,gid) in selected.items() if not n or stars[j]['n']==n]
  print('%-6s %4d %5d %5d %7d %8d %9d %10.0f'%(n or 'all',len(a),*(sum(x[k] for x in a) for k in ('calls','byJoint','jointStopped','jointNodes','jointProbes','wall'))))
