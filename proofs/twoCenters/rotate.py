from verify import flip,swap
from pathlib import Path
import subprocess as sp,sys,os
def variants(job):
 i,r,s,t,x,y,z,j=job
 a=(r,s,t);b=flip((x,y,z))
 return sorted(set((*u,*flip(v)) for u,v in [(a,b),(b,a),(swap(a),swap(b)),(swap(b),swap(a))]))
def pilot(p,i,x):
 a,b,c,r,s,t=x
 txt=sp.check_output([p,'0'],input=f'{i} {a} {b} {c}\n',env=dict(os.environ,R=str(r),S=str(s),T=str(t)),text=True)
 result=txt.split()
 assert len(result)==15 and result[1:3]==['1','1']
 return tuple(map(int,result[10:13]+result[4:6]))
def choose(job,p):
 i=job[0]
 if i<51:return job[1:7]
 def key(v):
  n8,n9,n10,test,work=pilot(p,i,v)
  return (v[0]!=2,n10,test+work,n9,n8,v)
 return min(variants(job),key=key)
if __name__=='__main__':
 for line in sys.stdin:
  job=tuple(map(int,line.split()))
  print(*job,*choose(job,sys.argv[1]),flush=True)
