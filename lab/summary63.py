"""Median of per-round wall-time sums on identical intervals."""
import collections,json,statistics,sys
D=collections.defaultdict(dict)
for line in open(sys.argv[1]):
    x=json.loads(line)
    k=(x['set'],x['n'],x['m'])
    r=D[k].setdefault(x['round'],[0]*9)
    r[0]+=1
    assert x['oldRun']['input']==x['nowRun']['input']
    for i,side in enumerate(('oldRun','nowRun')):
        for j,f in enumerate(['ms','nodes','directTrials','byDifference']):
            assert not x[side]['open']
            r[1+2*j+i]+=x[side][f]
print('set n m rounds count old_ms new_ms speed nodes_old nodes_new trials_old trials_new difference_old difference_new')
for k,v in D.items():
    count,a,b,*rest=map(statistics.median,zip(*v.values()))
    print(*k,len(v),count,round(a,2),round(b,2),round(a/b,3),*rest)
