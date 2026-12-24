from pathlib import Path
from collections import Counter
import sys,re
folder=Path(sys.argv[1])if len(sys.argv)>1 else Path('logs')
progress='--progress'in sys.argv
base=Path('logs')
config={int(h):(int(j),int(r))for j,h,r,*_ in map(str.split,(base/'norm-config.log').read_text().splitlines())}
raw=(base/'reroot.raw').read_text().splitlines()
assert len(config)==50 and config=={int(l.split()[0]):(i,int(l.split()[1]))for i,l in enumerate(raw)if l.split()[2]=='3'}
assert Counter(r for i,r in config.values())=={2:37,3:13}
cuts={int(l.split()[0])for l in (base/'commute-covers.log').read_text().splitlines()}&config.keys()
assert cuts=={973}
seen={};piece={};counts=Counter()
def parse(h,lines,k,part=None):
 if len(lines)<3 or not re.fullmatch(r'[0-9]+(?:\.[0-9]+)?(?:e[+-]?[0-9]+)?',lines[-1]):
  if progress:return
  raise ValueError((h,lines))
 j,r=config[h]
 assert h not in cuts
 if k=='norm2':assert r==2
 elif k=='norm3':assert h in (983,974,979,995,1003,968,998)
 elif k=='klein':assert h in (967,997,1010,1016)
 else:assert h==1013 and part is not None
 assert int(lines[0].split()[0])==j
 assert all('incomplete' not in s and 'timeout'not in s for s in lines)
 rows=[l.split()for l in lines if 'bans 'in l]
 assert len(rows)==r-1
 stats=Counter()
 for a in rows:
  assert int(a[a.index('forced')+1])==int(a[a.index('skips')+1])==0
  assert int(a[a.index('bans')+1])+int(a[a.index('adds')+1])+3<2**32
  assert int(a[a.index('calls')+1])==sum(map(int,a[a.index('work')+1:]))
  for key in ['opens','empty','calls','trials']:
   stats[key]+=int(a[a.index(key)+1])
 passrow=lines[-2].split()
 assert 'pass'in passrow and 0<=int(passrow[passrow.index('pass')+1])<2**31
 assert stats['opens']==stats['empty']==0
 assert stats['calls']>0
 stats['seconds']=float(lines[-1])
 counts.update(stats)
 if part is None:
  assert h not in seen;seen[h]=k
 else:
  assert part not in piece;piece[part]=stats
for name in ['norm2','norm3','klein']:
 f=folder/(name+'.log')
 if not f.exists():continue
 for m in re.finditer(r'^l(\d+)\n(.*?)(?=^l\d+\n|\Z)',f.read_text(),re.S|re.M):
  assert 'timeout'not in m[2]
  parse(int(m[1]),m[2].strip().splitlines(),name)
for f in (folder/'pieces').glob('*.log'):
 assert int(f.stem)in range(48)
 parse(1013,f.read_text().splitlines(),'pieces',int(f.stem))
if piece:
 print('1013 results',len(piece),'sum',sum(a['seconds']for a in piece.values()),'maximum',max(a['seconds']for a in piece.values()))
if len(piece)==48:seen[1013]='pieces'
print('verified',len(seen)+len(cuts),'pieces',len(piece),'remaining',sorted(config.keys()-seen.keys()-cuts),flush=True)
print('totals',counts,'methods',Counter(seen.values()),flush=True)
if not progress:
 assert len(piece)==48 and not config.keys()-seen.keys()-cuts
