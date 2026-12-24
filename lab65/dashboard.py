from pathlib import Path
import json,csv
def read(n):
    rows=[[],[],[]]
    for r in map(json.loads,open('logs/scale-%s.jsonl'%n)):
        if not r.get('init'):rows[r['v']].append(r)
    assert all(len(g)==256 for g in rows)
    return rows
measure=[read(i) for i in [1,2,3]]
data=[]
for i in range(256):
    a=measure[0][2][i]
    assert all(r[i]['pos']==i and r[i]['digest']==a['digest'] for rep in measure for r in rep)
    current=[a['learn'][j]-(measure[0][2][i-1]['learn'][j] if i else 0)for j in [3,4,5,15]]
    data.append([a['n'],a['m'],a['i'],[r[i].get('jointNodes',0) for r in measure[0]],[r[i].get('jointProbes',0)for r in measure[0]],current,[[r[i]['cpu']for r in rep]for rep in measure]])
out=Path('..') if Path.cwd().name=='lab65' else Path('.')
(out/'results65.html').write_text(Path('dashboard.tpl').read_text().replace('___JSON___',json.dumps(data,separators=(',',':'))))
with open(out/'stars65.csv','w',encoding='utf-8-sig',newline='')as f:
 w=csv.writer(f,delimiter=';')
 w.writerow(['position','n','m','index',*[f'{label}_{v}'for label in ['nodes','probes']for v in ['64','local','bank']],'hits','prior_stars','other_sizes','support_cuts',*[f'cpu_ms_{v}_pass{j}' for j in [1,2,3]for v in ['64','local','bank']]])
 for i,(n,m,code,a,b,h,r)in enumerate(data):w.writerow([i+1,n,m,code,*a,*b,*h,*[t for c in r for t in c]])
