"""Generate four blocks without using the progression64 profile generator."""
from itertools import combinations, product

def generate():
    distinct = set()
    for cuts in combinations(range(1,12),3):
        for gaps in product((1,2),repeat=8):
            steps = iter(gaps)
            blocks = [[0]]
            for i in range(1,12):
                if i in cuts:
                    blocks.append([0])
                else:
                    b = blocks[-1]
                    b.append(b[-1]+next(steps))
            distinct.add(tuple(sorted((len(b),tuple(b)) for b in blocks)))
    assert len(distinct)==2791
    idx = 0
    for blocks in sorted(distinct):
        rows = [b for _,b in blocks]
        def adjacent(b):
            return sum(y==x+1 for x,y in zip(b,b[1:]))
        q = sum(map(adjacent,rows))
        if not q:
            continue
        rows.sort(key=lambda b:(not adjacent(b), -len(b), b))
        masks = [sum(1<<j for j in b) for b in rows]
        odd = 0
        for b in rows:
            out = set()
            for a in b:
                out.symmetric_difference_update([a,a+1,a+2])
            odd += len(out)
        assert not odd%2
        yield (idx,4,q,12-odd//2,*masks)
        idx += 1
    assert idx==2776

if __name__=='__main__':
    for row in generate():
        print(*row)
