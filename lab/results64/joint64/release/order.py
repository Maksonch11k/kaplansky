"""Audit comparisons within 6.4 in a separate executable. No v4 clocks here."""
from pathlib import Path
import random,json,sys
if not __debug__:raise SystemExit('Run without -O')
folder=Path(__file__).resolve().parent
logs=Path(sys.argv[1])if len(sys.argv)>1 else folder
d=folder.parent
def lines(k):return (d/(k+'.in')).read_text().splitlines()
def get(k):return [json.loads(v) for v in (logs/k).read_text().splitlines()]
a=lines('8x8')+lines('square2')+lines('square3')
raw=lines('selection/8x8')
b=random.Random(741117).sample([s for s,v in zip(raw,(d/'selection/8x8.screen').read_text().splitlines()) if not json.loads(v)['done'] and s not in set(a)],128)
assert b==lines('release/independent')
assert len(set(b)&set(lines('square4')))==4
def stats(label,rows,repeats,ext):
    def group(tag):
        results=[get(tag+i+ext)for i in repeats]
        for r in results:
            assert len(r)==len(rows)
            for record,line in zip(r,rows):
                assert [record[k] for k in ('n','m','i')]+[8]+record['edges']==list(map(int,line.split()))
                assert record['excluded'] and record['reason']=='closed' and not record['open']
        for values in zip(*results):
            assert len({(x['nodes'],x['probes'])for x in values})==1
        return [sum(x['cpu']for x in values)/len(repeats)for values in zip(*results)]
    x=group('base');y=group('final')
    print(label,len(rows),round(sum(x),4),round(sum(y),4),round(sum(x)/sum(y),3),'slower',sum(u<v for u,v in zip(x,y)))
stats('square 104',a,['1','2'],'.abba')
stats('separate 128',b,[''],'.ind')

