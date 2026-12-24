import json,sys,collections
refs={}
for file in sys.argv[1:]:
 by=collections.defaultdict(list)
 for l in open(file):
  x=json.loads(l)
  by[(x['folder'],x['phase'])].append(x)
 for (_,phase),rows in by.items():
  series=[x for x in rows if 'wall' in x]; totals=[x for x in rows if x.get('total')]; usage=[x for x in rows if 'before' in x]
  if not totals or len(usage)!=len(series):print(file,phase,'INCOMPLETE',len(series));continue
  t,=totals
  boundaries=[(g['id'],[(x['i'],x['from'],x['until']) for x in g['rows']]) for g in series]
  assert refs.setdefault('bounds',boundaries)==boundaries and refs.setdefault('suite',t['suite'])==t['suite']
  assert refs.setdefault('ms',t['ms'])==t['ms']
  assert not any(x.get('unfinished') for x in series),'Unfinished stars; use stars.py'
  a=lambda k:sum(x[k] for x in series)
  print(file,phase,t['mode'],len(series),'%.3fs wall %.3fs cpu %.1f MiB peak %.3fs init %.3fs start %.3fs search %.3fs save tests %d prior %d/%d'%(t['elapsed']/1000,t['cpu']/1000,t['peakKiB']/1024,t['opened']/1000,a('startup')/1000,a('work')/1000,a('save')/1000,a('tests'),sum(x['before']['system'] for x in usage),sum(x['before']['pair'] for x in usage)))
  print('size   tests   startup  worker_ms   save_ms   wall_ms     hits trialHits  established system/pair')
  for x,u in zip(series,usage):
   assert x['id']==u['id']
   print('%s %8d %7.0f %10.0f %9.0f %10.0f %8d %8d %8d/%d'%(x['id'],x['tests'],x['startup'],x['work'],x['save'],x['wall'],x['hits'],x['trialHits'],u['before']['system'],u['before']['pair']))
