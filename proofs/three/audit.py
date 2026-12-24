from pathlib import Path
from tasks import jobs
from collections import Counter
if not __debug__:raise SystemExit('enable assertions')
p=Path('logs')
expected=set(jobs())
assert len(expected)==3191
found={}
for l in (p/'search.log').read_text().splitlines():
 n,e,s,t,q,h,done,trials,hits,cnt,checks,opens,seconds,*tail=l.split()
 key=tuple(map(int,[n,e,s,t,q,h]))
 assert key in expected and key not in found
 assert done=='1'and opens=='0'and tail[-3]==cnt and tail[0]=='1'
 assert len(tail)==2+int(n)
 found[key]=int(cnt)
assert expected==found.keys()
components=Counter()
for l in (p/'components.raw').read_text().splitlines():
 name,l=l.split(' ',1)
 n,e,s,t,q,h=key=tuple(map(int,name.split('.')))
 assert key in found and n<9
 i,j,k,w,m,*a=map(int,l.split())
 assert [i,j,k,w]==[n,s,t,q]
 assert sorted(a)==[i for i in range(4*n)if not m>>i&1]
 assert len(a)==2*e and m.bit_count()==4*n-2*e
 b=Counter(tuple(sorted((u//4,v//4)))for u,v in zip(a[::2],a[1::2]))
 assert len(b)==e-h and max(b.values(),default=1)<=2
 components[key]+=1
for key,val in found.items():
 if key[0]!=9:assert val==components[key]
print('Complete',len(found),'connected matchings checked',sum(v for k,v in found.items()if k[0]==9))
