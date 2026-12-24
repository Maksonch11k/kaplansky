from pathlib import Path
import math
if not __debug__: raise RuntimeError('Assertions required')
base=Path('../twoCenters')
cases=list(range(26,605,50))
planned=(base/'actual').read_text().splitlines()
logs=(base/'results.log').read_text().splitlines()
rows=[line.split() for line in Path('results.log').read_text().splitlines()]
assert len(rows)==len(cases)==12
assert len(planned)==len(logs)==604
for n,row in zip(cases,rows):
 assert len(row)==30 and int(row[0])==n
 original=logs[n-1].split()
 assert row[1:15]==planned[n-1].split() and row[1:9]==original[:8]
 f=row[15:]
 assert f[:3]==original[8:11]==[row[1],'1','1']
 assert f[7:9]==original[15:17]==['0','0']
 assert int(f[3])==sum(map(int,f[10:]))>=int(original[11])
 assert math.isfinite(float(f[9])) and float(f[9])>=0
assert sum(int(row[1])<51 for row in rows)==2
print(len(cases),'verified',sum(int(r[18])for r in rows),'nodes',round(sum(float(r[24])for r in rows),2),'CPU seconds')
