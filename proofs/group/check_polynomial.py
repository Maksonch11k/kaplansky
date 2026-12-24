"""Recount all block multisets without using the JS recursion or its pruning."""
from collections import Counter
import json
from math import comb
from pathlib import Path
import re

def count(bits,m):
    types=Counter()
    w=bits.bit_length()-1
    def add(s,at,prod):
        v=prod.bit_count()
        if v<=m-6:
            types[s,v]+=1
        if s<m-3:
            for j in range(at+1,at+w+1):
                add(s+1,j,prod^(bits<<j))
    add(1,0,bits)
    ways=Counter({(0,0,0):1})
    for (s,v),k in types.items():
        prev=ways.copy()
        for (u,y,l),h in prev.items():
            for q in range(1,1+min((m-u)//s,(m-y)//v)):
                ways[u+q*s,y+q*v,min(4,l+q)]+=h*comb(k+q-1,q)
    return ways[m,m,4]

def check():
    d=Path(__file__).parent
    head=(d/'../../native/polynomial_data.hpp').read_text()
    expected=set()
    for a,b in re.findall(r'\{(\d+),(\d+)\}',head):
        code=int(a)
        n=code.bit_count()+1
        lower={3:19,4:14}.get(n,max(3,16-n))
        for m in range(lower,int(b)):
            if n*m%2==0:
                expected.add((code,m))
    rows=0
    for line in (d/'polynomial.jsonl').read_text().splitlines():
        p=json.loads(line)
        key=sum(1<<int(i) for i in p['L'].split(',')),p['m']
        expected.remove(key)
        assert p['done'] and not p['open']
        assert count(*key)==p['plans'],key
        rows+=1
    assert rows and not expected
    print(rows,'polynomial proofs, independent multiset counts OK')
if __name__=='__main__':
    check()
