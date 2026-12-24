from pathlib import Path
import sys
files=sorted(Path('logs').glob('*.log'))
jobs={}
for p in files:
 n,l,b=map(int,p.stem.split('.'))
 lines=p.read_text().splitlines()
 assert n==7and l in range(2,14-n)and b>=0
 assert len(lines)==2 and lines[1]=='shorts 0',p
 fields=lines[0].split()
 assert fields[3:6]==['|',str(l),'complete']and fields[8]=='0',p
 assert len(fields)==23-l and sum(map(int,fields[10:]))==int(fields[6]),p
 if len(sys.argv)>1:
  fresh=(Path(sys.argv[1])/p.name).read_text().split()
  old=p.read_text().split()
  assert old[:9]+old[10:]==fresh[:9]+fresh[10:],p
 jobs.setdefault((n,l),set()).add(b)
for n in [7]:
 for l in range(2,14-n):
  blocks=jobs[n,l]
  if blocks=={0}:continue
  # first contact for L<=4 never internal
  assert l<=4
  choices={2*k+j-1 for k in range(1,l+1) if 14-n-l>=k for j in range(1 if l%2 else 2)}
  assert blocks==choices,(n,l,blocks,choices)
print('Verified',len(files),'jobs')
