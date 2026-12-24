import json,sys,math
series=[]
for f in sys.argv[1:]:
 a=[json.loads(line) for line in open(f)]
 seq=[x for x in a if 'rows' in x];total,=[x for x in a if x.get('total')]
 assert len(seq)==8 and sum(len(x['rows']) for x in seq)==464
 signature=[(x['id'],[(r['i'],r['from'],r['until']) for r in x['rows']]) for x in seq]
 if series:assert series[0][1]==signature and series[0][2]['suite']==total['suite']
 series.append((seq,signature,total))
 print(f, 'cpu %.3f wall %.3f elapsed after open %.3f worker CPU %.3f'%(total['cpu']/1000,total['elapsed']/1000,(total['elapsed']-total['opened'])/1000,sum(x['workCPU'] for x in seq)/1000))
 print('size   tests cpu_ms workCPU_ms save_ms projection [checks, projected, proved, learned, reused, saved]')
 for x in seq:print('%-5s %7d %7d %7d %7d '%(x['id'],x['tests'],round(x['cpu']),round(x['workCPU']),round(x['save'])),x.get('projections',{}).get('values'))
 print('totals',sum(x['tests'] for x in seq),[sum(x.get('projections',{}).get('values',[0]*6)[i] for x in seq) for i in range(6)])
if len(series)==2:
 a,b=[e[0] for e in series]
 print('relative cost second/first (raw worker CPU)')
 for i in range(8):print(a[i]['id'],round(b[i]['workCPU']/a[i]['workCPU'],3))
