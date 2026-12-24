"""Medians over three runs of the same ordinal intervals."""
from collections import defaultdict
from statistics import median
from pathlib import Path
import json,sys
data=defaultdict(list)
for name in sys.argv[1:] or [Path(__file__).with_name('comparison56.jsonl')]:
 for row in Path(name).read_text(encoding="utf-8-sig").splitlines():
    r=json.loads(row)
    data[r['name'],r['n'],r['m'],r['version'],r['learning']].append(r)
fields='ms nodes learnedRules portableRules removedPairs byRule ruleJumps ruleEquations ruleOverlaps ruleSubsets ruleArchive directTrials'.split()
print('suite n m version learning count',*fields)
for key,rows in data.items():
    by=defaultdict(list)
    for r in rows:by[r['round']].append(r)
    assert sorted(by)==[0,1,2]
    indices=sorted(t['index'] for t in by[0])
    assert len(set(indices))==len(indices) and all(sorted(t['index'] for t in s)==indices for s in by.values())
    print(*key,len(by[0]),*[round(median(sum(t[f] for t in s) for s in by.values()),2) for f in fields])
