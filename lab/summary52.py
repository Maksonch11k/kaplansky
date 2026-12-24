"""Fixed ordinal intervals. The worker benchmark uses complete seven-interval totals."""
import json
from pathlib import Path
from statistics import median
from collections import defaultdict

here=Path(__file__).parent
def read(name):
    for line in (here/name).read_text(encoding="utf-8-sig").splitlines():
        yield json.loads(line)

native=defaultdict(lambda:defaultdict(list))
for r in read('comparison52.jsonl'):
    native[r['name'],r['n'],r['m'],r['version']][r['index']].append(r)
print('suite n m version intervals ms visits cuts probes')
for key,data in native.items():
    assert all(sorted(t['round'] for t in group)==[0,1,2] for group in data.values())
    def total(field):
        return sum(median(r[field] for r in group) for group in data.values())
    print(*key,len(data),round(total('ms'),2),total('nodes'),total('cuts'),total('probes'))
    if key[0]=='live52':
        for group in data.values():
            print('  ',group[0]['i'],round(median(r['ms'] for r in group),2),median(r['nodes'] for r in group))
workers=defaultdict(lambda:defaultdict(list))
for r in read('workers52.jsonl'):
    workers[r['version']][r['round']].append(r)
print('worker version ms visits exported hits commits')
for version,rounds in workers.items():
    assert sorted(rounds)==[0,1,2]
    assert all(len(group)==len(set(t['i'] for t in group))==7 for group in rounds.values())
    def aggregate(field):
        return round(median(sum(r[field] for r in group) for group in rounds.values()),2)
    print('worker',version,*[aggregate(field) for field in ('ms','nodes','saved','hits','calls')])
parallel=defaultdict(list)
for r in read('parallel52.jsonl'):
    assert r['workers']==len(r['times'])==7
    parallel[r['version']].append(r)
print('parallel version ms visits exported hits commits')
for version,rounds in parallel.items():
    assert sorted(t['round'] for t in rounds)==[0,1,2]
    print('parallel',version,*[round(median(t[key] for t in rounds),2) for key in ('ms','nodes','saved','hits','commits')])
