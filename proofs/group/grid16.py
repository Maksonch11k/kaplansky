"""Finite check for (1+t+...+t^6+x) beta=0 and weight(beta)=16."""
from collections import Counter, defaultdict
from itertools import combinations, combinations_with_replacement, product


def norm(p):
    x = min(i for i, j in p)
    y = min(j for i, j in p)
    return frozenset((i-x, j-y) for i, j in p)


def boundary(p):
    return [p ^ {(i+d, j+1-d) for i, j in p} for d in (1, 0)]


def pieces():
    """Grow all connected sets in a box of feasible size."""
    now = {frozenset([(0, 0)])}
    while now:
        nxt = set()
        for p in now:
            u, v = boundary(p)
            a, b = len(u)//2, len(v)//2
            if a+b <= 7 and max(a, b) <= 5:
                yield p, a, b
            if len(p) >= 12:
                continue
            for x, y in p:
                for q in [(x+1, y), (x-1, y), (x, y+1), (x, y-1)]:
                    if q in p:
                        continue
                    pp = norm(p | {q})
                    w, h = max(i for i, j in pp), max(j for i, j in pp)
                    if w+h <= 5 and max(w, h) <= 4:
                        nxt.add(pp)
        now = nxt


def plans():
    groups = defaultdict(list)
    for p, a, b in pieces():
        groups[(a, b)].append(p)
    for r in (4, 5, 6):
        keys = sorted(k for k in groups if max(k) <= 9-r)
        for sizes in combinations_with_replacement(keys, r):
            if sum(i for i, j in sizes) != 8 or sum(j for i, j in sizes) != 8:
                continue
            if sum(i*j for i, j in sizes) < 14:
                continue
            for ps in product(*(groups[k] for k in sizes)):
                if sum(map(len, ps)) < 14:
                    continue
                if any(sizes[i] == sizes[i+1] and sorted(ps[i]) > sorted(ps[i+1])
                       for i in range(r-1)):
                    continue
                yield ps


def buckets(a, d):
    result = defaultdict(list)
    for k in a:
        result[k % d].append(k)
    return result


def arrangements(parts, r, d):
    """Assign each non-root piece to its least-indexed coset representative."""
    for ids in combinations(range(1, len(parts)), len(parts)-r):
        options = [[(k, c) for k in range(i) if k not in ids for c in range(d)]
                   for i in ids]
        for shifts in product(*options):
            data = {i: [list(z), list(v)] for i, (z, v) in enumerate(parts)
                    if i not in ids}
            merged = set()
            for i, (k, c) in zip(ids, shifts):
                merged.add(k)
                for h in [0, 1]:
                    data[k][h].extend(c+j for j in parts[i][h])
            yield [(buckets(z, d), buckets(v, d), i in merged)
                   for i, (z, v) in data.items()]


def trials(parts, rectangle=False):
    big = max((a for pair in parts for a in pair), key=len)
    divisors = {d for i, k in enumerate(big) for h in big[:i]
                for d in range(2, k-h+1) if (k-h) % d == 0}
    for r in range(4, len(parts)+1):
        ds = divisors
        if len(big) < r:
            assert r == len(parts) or (rectangle and r == 5 and len(parts) == 6)
            ds = range(2, 2*max(max(v) for pair in parts for v in pair)+1)
        for d in ds:
            if rectangle and d == 2:
                continue
            if any(len(z) >= r and len({u % d for u in z}) >= r
                   for pair in parts for z in pair):
                continue
            for data in arrangements(parts, r, d):
                if any(max(len(z), len(v)) >= r for z, v, _ in data):
                    continue
                out = sorted(len(lst) for z, v, _ in data for lst in z.values())
                inc = sorted(len(lst) for z, v, _ in data for lst in v.values())
                if out != inc:
                    continue
                if all(len(z)+len(v) < r for z, v, _ in data):
                    yield d, -1, data
                if d < 3:
                    continue
                for c in range(d):
                    deg = [len({(i+c) % d for i in z} | set(v)) for z, v, _ in data]
                    if min(deg) >= 2 and max(deg) < r and sum(deg) % 2 == 0:
                        yield d, c, data


def match(d, c, data, symbolic=False):
    ports = []

    def add(i, u, v, merged):
        # Actual shifts inside a merged coset are known only modulo d.
        s = None if merged or not u or not v else u[0]-v[0]
        ports.append((i, len(u), len(v), s))

    for i, (z, v, merged) in enumerate(data):
        for k, u in z.items():
            add(i, u, v.get((k+c) % d, []) if c >= 0 else [], merged)
        for k, t in v.items():
            if c < 0 or (k-c) % d not in z:
                add(i, [], t, merged)
    deg = Counter(p[0] for p in ports)

    def visit(left, used, total):
        if not left:
            return True
        i, u, v, s = left[0]
        for k, (j, a, b, t) in enumerate(left[1:], 1):
            if i == j or a != v or b != u or deg[i]+deg[j] == 4 or (i, j) in used:
                continue
            value = total
            if s is not None and t is not None:
                # With a formal length only identical linear forms are forbidden.
                if s == t or (not symbolic and
                              ((s-t) % (2*d) == 0 or total is not None and total != s+t)):
                    continue
                value = s+t
            if visit(left[1:k]+left[k+1:], used | {(i, j), (j, i)}, value):
                return True
        return False

    return visit(ports, set(), None)


def check(length):
    assert length >= 7
    counts, tests = Counter(), Counter()
    for ps in plans():
        counts[len(ps)] += 1
        parts = [[sorted(i+j*length for i, j in v) for v in boundary(p)] for p in ps]
        for d, c, data in trials(parts):
            tests[(len(ps), len(data))] += 1
            if match(d, c, data):
                raise RuntimeError(("unresolved", length, parts, d, c, data))
    print("length", length, "plans", sorted(counts.items()))
    print("matching trials", sorted(tests.items()), "unresolved", 0)


if __name__ == '__main__':
    check(7)
