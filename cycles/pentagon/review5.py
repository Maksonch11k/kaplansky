import sys
sys.path.insert(0,"../../../../turbo64/chains")
from shortq import walk,finite
def reduce(w):
    s=''
    for i in w:
        if s and (s[-1]+i) in ('aa','bB','Bb'):s=s[:-1]
        else:s+=i
    while len(s)>1 and (s[-1]+s[0]) in ('aa','bB','Bb'):s=s[1:-1]
    return min(s[i:]+s[:i]for i in range(len(s)))
def forms(w):
    seen={reduce(w)}
    while True:
        t={reduce(''.join({'a':'a','b':b,'B':b[::-1].swapcase().replace('A','a')}[x]for x in q)) for w in seen for q in (w,w[::-1]) for b in ('b','B','ab','ba')}
        if t==seen:return seen
        seen=t
words=[''.join('abB'[i]for i in w)for s,t,w in walk(4)if not finite([w])]
for w in ('bbbb','abbabb','abbaBB','ababaBB','abaBabaB'):
    S=forms(w)
    print(w,[v for v in words if reduce(v) in S])
    words=[v for v in words if reduce(v) not in S]
assert not words
