"""Five terms 1+(1+t)u(1+t) at second weight 12. Python 3.10+."""
from collections import Counter
from itertools import combinations
from grid16 import trials, match


def seqs(k, total):
    if k == 1:
        yield (total,)
        return
    for i in range(1, total-k+2):
        for rest in seqs(k-1, total-i):
            yield (i,)+rest


def cases(weight):
    for p in range(4, 7):
        singletons = (24-weight)//2-(6-p)
        if singletons < 0:
            continue
        for lengths in seqs(6, weight):
            if lengths.count(1) != singletons:
                continue
            for cut in combinations(range(1, 6), p-1):
                runs = tuple(lengths[i:j] for i, j in zip((0,)+cut, cut+(6,)))
                if sorted(runs) != list(runs):
                    continue
                parts = []
                for block in runs:
                    z = set()
                    start = 0
                    for a in block:
                        z.update(range(start, start+a))
                        start += a+1
                    parts.append([sorted(z), sorted(z ^ {i+2 for i in z})])
                assert sum(len(v) for z, v in parts) == weight
                yield parts


def check():
    for weight in (20, 22, 24):
        count, survivors = 0, Counter()
        for parts in cases(weight):
            count += 1
            for d, c, data in trials(parts, rectangle=True):
                if not match(d, c, data):
                    continue
                survivors[(len(parts), len(data), d, c)] += 1
                if len(data) == 4 and d == 3 and c >= 0:
                    continue
                if all(z == [0, 1, 2, 3] for z, v in parts) and len(parts) == 6:
                    continue
                raise RuntimeError(("unresolved", weight, parts, d, c, data))
        print("weight", weight, "plans", count, "exceptions", sorted(survivors.items()))


if __name__ == '__main__':
    check()
