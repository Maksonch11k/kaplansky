from pathlib import Path
import sys
n=8
d=Path('logs')
expected=set()
for length in range(2,6):
 if length==5:
  expected.add(f'8.{length}.0.0.log')
  continue
 for h in range(1,min(length,14-n-length)+1):
  for j in range(1 if length%2 else 2):
   b=2*h+j-1
   for part in (range(1,13) if length==3 and b==1 else [0]):
    expected.add(f'8.{length}.{b}.{part}.log')
actual={p.name for p in d.glob('*.log')}
assert actual==expected,(sorted(expected-actual),sorted(actual-expected))
calls=0
seconds=0.0
for name in sorted(expected):
 p=d/name
 n,l,b,t=map(int,p.stem.split('.'))
 lines=p.read_text().splitlines()
 assert len(lines)==2 and lines[1]=='shorts 0',p
 fields=lines[0].split()
 assert fields[3:6]==['|',str(l),'complete']and fields[8]=='0',p
 assert len(fields)==23-l and sum(map(int,fields[10:]))==int(fields[6]),p
 if len(sys.argv)>1:
  fresh=(Path(sys.argv[1])/name).read_text().split()
  old=p.read_text().split()
  assert old[:9]+old[10:]==fresh[:9]+fresh[10:],p
 calls+=int(fields[6])
 seconds+=float(fields[9])
print('Verified',len(expected),'jobs',calls,'calls',round(seconds,2),'CPU seconds')
