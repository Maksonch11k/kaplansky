"""Verify forbidden earlier graph tests on maximal positive partial graphs."""
from pathlib import Path
from itertools import permutations,combinations
import json,sys,subprocess
root=Path(__file__).resolve().parent
def edgepair(a,b):return tuple(sorted((a,b)))
allgraphs=[]
cases=0
for m in (14,15):
    for typ,tag in [(5,'tr'),(6,'sq')]:
        for g in json.loads((root/(tag+'4-'+str(m)+'.json')).read_text()):
            E=g['edges']
            A=[set() for _ in range(m)]
            for a,b in E:A[a].add(b);A[b].add(a)
            assert all(len(q)==4 for q in A)
            assert all(len(q&r)<=2 for q,r in combinations(A,2))
            if typ==5:
                S={0,1,2}
                for a,b,c in permutations(S):
                    for z in A[a]-S:
                        # If the row-unlabelled graph is admissible, these
                        # conditions work for all colour permutations at once.
                        if m==14:assert all(A[z]&A[r] for r in A[b]-S)
                        else:assert len(A[z]&set.union(*(A[r] for r in A[b]-S)))>=2
                        cases+=1
            else:
                assert all(not A[u]&A[v] for u,v in E)
            allgraphs.append(f'{typ} {m} '+' '.join(str(x) for e in E for x in e))
p=subprocess.run([sys.argv[1]],input='\n'.join(allgraphs)+'\n',text=True,check=True)
print('fifth family orientations',cases)
