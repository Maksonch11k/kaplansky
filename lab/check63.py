"""Validate the shipped measurements. Run without python -O."""
from pathlib import Path
import collections
import json
import re
import sys

if not __debug__:
    sys.exit('Run with assertions enabled')
base=Path(__file__).parent
def read(file):
    return [json.loads(line) for line in (base/file).read_text(encoding="utf-8").splitlines()]
def paired(file,count,repeats):
    q=read(file)
    assert len(q)==count*repeats
    ids=collections.defaultdict(dict)
    for x in q:
        key=(x['set'],x['index'],x['n'],x['m'])
        run=x['round']
        assert 0<=run<repeats and run not in ids[key]
        old=x['oldRun']
        new=x['nowRun']
        assert (x['old'],x['now'])==('6.2.1','6.3.0')
        assert old['input']==new['input'] and re.fullmatch('[a-f0-9]{64}',old['input'])
        assert old['open']==new['open']==0
        assert min(old.pop('ms'),new.pop('ms'))>0
        ids[key][run]=x
    assert len(ids)==count
    for series in ids.values():
        assert len({x['oldRun']['input'] for x in series.values()})==1
    return ids

main=paired('paired63.jsonl',73,3)
assert main==paired('pairedWin63.jsonl',73,3)
audit=paired('auditWin63.jsonl',37,3)
short=paired('extendedWin63.jsonl',172,2)
series={**main,**audit,**short}
assert len(series)==282
hashes={v[0]['oldRun']['input'] for v in series.values()}
sizes={(n,m) for _,_,n,m in series}
print('Both systems match on 219 pairs, excluding duration.')
print(len(hashes),'distinct inputs,',len(sizes),'distinct shapes in all benchmark suites.')
reducers=read('reduce63.jsonl')
assert len(reducers)==36
stages=collections.defaultdict(set)
for x in reducers:
    stages[x['stage']].add((x['sha'],x['count'],x['ok'],x.get('deleted')))
assert len(stages)==6 and all(len(s)==1 for s in stages.values())
assert stages['systems']==stages['systems-warm']
assert next(iter(stages['systems']))[3]==3324
assert next(iter(stages['revisit-4096']))[2]>=128
print('All reducer result digests match.')
full=read('full63.jsonl')
assert len(full)==44 and all(x['open']==0 for x in full)
assert all(x['starts']=={3:4,4:28,5:213}[x['n']] for x in full)
workers=read('workers63.jsonl')
assert len(workers)==180
for r in range(3):
    left,right=([tuple(x.get(k) for k in ('n','m','i','key','source')) for x in workers if x['round']==r and x['version']==v] for v in ('6.2.1','6.3.0'))
    assert left==right and len(left)==30
runtime=read('runtime63-final.jsonl')
assert len(runtime)==10 and all(x['open']==0 and x['backend']=='native' for x in runtime)
assert all(x['status']==('paused' if x['n']==5 else 'excluded') for x in runtime)
print('Full traversals, worker inputs and runtime statuses checked.')
