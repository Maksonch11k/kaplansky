import json,sys,collections,statistics as st
for path in sys.argv[1:]:
 a=collections.defaultdict(lambda: collections.defaultdict(collections.Counter))
 for line in open(path):
  v=json.loads(line); b=v['oldRun'];c=v['nowRun']
  assert b['input']==c['input'] and not (b['open'] or c['open'])
  for dim in [str(v['n'])+'x'+str(v['m']),'all']:
   x=a[dim][v['round']];x.update(n=1,ms1=b['ms'],ms2=c['ms'],cpu1=b['cpu'],cpu2=c['cpu'],nodes1=b['nodes'],nodes2=c['nodes'],t1=b['directTrials'],t2=c['directTrials'],win=c['cpu']<b['cpu'])
 print(path)
 for key,r in a.items():
  g=lambda k: st.median(x[k] for x in r.values())
  print('%8s %3d %.1f/%.1f CPU %.2fx wall %.2fx nodes %d/%d probes %d/%d win %d'%(key,g('n'),g('cpu1'),g('cpu2'),g('cpu1')/g('cpu2'),g('ms1')/g('ms2'),g('nodes1'),g('nodes2'),g('t1'),g('t2'),g('win')))
