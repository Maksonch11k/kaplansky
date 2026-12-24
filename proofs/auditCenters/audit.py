from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import subprocess as sp,sys,os,time
if not __debug__:raise SystemExit(2)
base=Path('../twoCenters')
cases=list(range(26,605,50))
planned=(base/'actual').read_text().splitlines()
logs=(base/'results.log').read_text().splitlines()
assert len(planned)==len(logs)==604
exe,out,mode=sys.argv[1:]
def task(n):
 original=logs[n-1].split()
 rec=planned[n-1].split()
 assert original[:8]==rec[:8]
 i=rec[0]
 a,b,c,r,s,t=rec[8:]
 data=sp.check_output([exe,'0'],input=' '.join((i,a,b,c))+'\n',text=True,env=dict(os.environ,R=r,S=s,T=t))
 f=data.split()
 assert len(f)==15 and f[:3]==original[8:11]==[i,'1','1']
 assert f[7:9]==original[15:17]==['0','0']
 assert int(f[3])==sum(map(int,f[10:])) and int(f[3])>=int(original[11])
 print(n,data.strip(),flush=True)
 return [str(n),*rec,*f]
def fixed(rows):
 return [row[:24]+row[25:]for row in rows]
start=time.monotonic()
with ThreadPoolExecutor(3)as pool:
 rows=list(pool.map(task,cases))
Path(out).write_text(''.join(' '.join(row)+'\n'for row in rows))
print('nodes',sum(int(r[18])for r in rows),'CPU',sum(float(r[24])for r in rows),'elapsed',time.monotonic()-start)
if mode=='compare':
 assert fixed(rows)==fixed([s.split()for s in Path('results.log').read_text().splitlines()])
else:assert mode=='record'
