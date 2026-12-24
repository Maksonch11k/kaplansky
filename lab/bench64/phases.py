import json,sys,collections
for f in sys.argv[1:]:
 a=json.load(open(f))
 print(f,'phase, packets, gap ms, gap percent, save, reduction, transit, restore, CPU %')
 prev={}
 data=collections.defaultdict(collections.Counter)
 for p in a['log']:
  q=prev.get(p['tid']);prev[p['tid']]=p
  if not q:continue
  assert p['begin']>=p['send']>=q['recv']>=q['end']
  state='busy' if q['pending']>=4096 else 'free'
  for stage in [state,'total']:
   c=data[stage];c['packets']+=1
   c['span']+=p['end']-q['end']
   c['gap']+=p['begin']-q['end']
   c['transit']+=p['begin']-p['send']
   c['cpu']+=p['cpu']
   c['restore']+=p['restore']
   for e in a['events']:
    overlap=max(0,min(e['end'],p['begin'])-max(e['begin'],q['end']))
    c[e['kind']]+=overlap
 for state,c in data.items():
  print(state,c['packets'],*(round(x,2)for x in [c['gap'],100*c['gap']/c['span'],c['save'],c['reduce'],c['transit'],c['restore'],100*c['cpu']/c['span']]))
 for p in a['log']:
  if p['saturated']:print('saturated',p.get('parts'),round(p['end']-p['begin']),p['pending'])
