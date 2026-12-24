"""Reconcile repeated 192-star prefix and verify invariance within each build."""
import json
signatures={}
for f,tag in [('stars-A','control'),('stars-joint','prototype'),('stars-recheck','control'),('stars30-A','control'),('stars30-joint','prototype')]:
 g=[x for l in open(f+'.log') if 'rows' in (x:=json.loads(l))][:9]
 assert len(g)==9 and sum(len(r['rows']) for r in g)==192
 signature=[(r['id'],x['i'],x['j'],x['calls'],x['byJoint'],x['jointNodes'],x['jointProbes'],x['jointStopped'],x['tests']) for r in g for x in r['rows']]
 assert signatures.setdefault(tag,signature)==signature
 assert all(x.get('done',True) for r in g for x in r['rows'])
 print(f,tag,'wall, cpu, worker cpu, save (seconds)',*(round(sum(r[k] for r in g)/1000,3) for k in ['wall','cpu','workCPU','save']))
