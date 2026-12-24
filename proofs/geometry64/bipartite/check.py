"""Verify all three successful exits and the complete depth counters."""
from pathlib import Path
import re,sys,hashlib
out=Path(sys.argv[1] if len(sys.argv)>1 else 'result')
def require(test,reason):
    if not test:raise ValueError(reason)
def sha(f): return hashlib.sha256(f.read_bytes()).hexdigest()
here=Path(__file__).resolve().parent
for row in (here/'source.sha256').read_text().splitlines():
    h,f=row.split('  ',1)
    require(sha(here/f)==h,f'Unexpected source {f}')
tot=cores=0
for i in range(3):
    prefix=out/str(i)
    require(prefix.with_suffix('.status').read_text().strip()=='0','Search failed')
    require(prefix.with_suffix('.bin').stat().st_size==0,'Unresolved assignments')
    lines=prefix.with_suffix('.log').read_text().splitlines()
    require(len(lines)>30,'Missing final accounting')
    match=re.fullmatch(r'k 12 L 30 aut 72 tested (\d+) left 0 cpu [0-9.e+-]+ cores (\d+) done 1',lines[-31])
    require(match,'Search incomplete')
    visits,num=map(int,match.groups())
    records=[]
    for line in lines[-30:]:
        numbers=line.split()
        require(numbers[2::2]==['canon','pass','group','shift','repeat','HLT'],'Bad row')
        stats=list(map(int,numbers[1::2]))
        require(stats[1]<=stats[0] and stats[1]>=sum(stats[2:]) and stats[5]==0,'Bad accounting')
        records.append(stats)
    require(records[0][:3]==[1,1,1] and sum(x[1] for x in records)==visits,'Invalid number of visits')
    require(records[8][2]==num and records[-1][2]==0,'Unexpected survivors')
    tot+=visits; cores+=num
    print(i,visits,num)
print('COMPLETE',tot,'visits',cores,'labelled six-column prefixes, 0 open')
