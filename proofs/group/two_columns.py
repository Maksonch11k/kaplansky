"""Necessary conditions for two unseen columns. No external dependencies."""
from itertools import combinations, product
from check import component_upper


def colors(forced, conflict):
    """Return possible loads in the first column and all parity implications."""
    sizes, opposite, same = 1, {}, {}
    unseen = set(forced)
    while unseen:
        start = unseen.pop()
        parts = [{start}, set()]
        todo = [(start, 0)]
        while todo:
            i, p = todo.pop()
            if conflict[i] & parts[p]:
                return 0, {}, {}
            for j in unseen & conflict[i]:
                unseen.remove(j)
                parts[1-p].add(j)
                todo.append((j, 1-p))
        sizes = (sizes << len(parts[0])) | (sizes << len(parts[1]))
        for p in (0, 1):
            for i in parts[p]:
                same[i], opposite[i] = parts[p], parts[1-p]
    return sizes, same, opposite


def row_capacity(choices, required, need):
    """Map all required cells, then maximize the number of used rows."""
    owner = {}

    def augment(i, seen):
        for r in choices[i]:
            if r in seen:
                continue
            seen.add(r)
            if r not in owner or augment(owner[r], seen):
                owner[r] = i
                return True
        return False

    for i in required:
        if not augment(i, set()):
            return False
    for i in choices.keys() - required:
        if len(owner) >= need:
            break
        augment(i, set())
    return len(owner) >= need


def possible(n, h, internal, conflict, labels=None):
    """All exclusions must be proved; unknown pairs and labels stay allowed.

    internal is the old-cell graph. conflict forbids sharing a new column.
    labels(x, s, y) gives rows r compatible with X=a_s C and Y=a_r C.
    """
    b = len(internal)
    if b % 2:
        return False
    upper = min(n, b // 2)
    lower = max(n - h, (b - component_upper(internal, range(b))) // 2)
    forced = {i for i in range(b) if not internal[i]}
    sizes, same, opposite = colors(forced, conflict)
    if not any((sizes >> z) & 1 for z in range(max(0, len(forced)-upper), upper+1)):
        return False
    if upper < lower:
        return False
    for x in forced:
        candidates = set(range(b)) - {x} - opposite[x] - conflict[x]
        if len(candidates) < lower - 1:
            return False
        if labels is None:
            continue
        for s in range(n):
            rows = {y: set(labels(x, s, y)) - {s} for y in candidates}
            if row_capacity(rows, same[x] - {x}, lower - 1):
                break
        else:
            return False
    return True


def graphs(b):
    pairs = list(combinations(range(b), 2))
    for mask in range(1 << len(pairs)):
        adj = [set() for _ in range(b)]
        for j, (u, v) in enumerate(pairs):
            if mask >> j & 1:
                adj[u].add(v)
                adj[v].add(u)
        yield adj


def check_colors():
    b = 6
    forced = set(range(b))
    cases = odd = unbalanced = 0
    for adj in graphs(b):
        sizes, same, opp = colors(forced, adj)
        masks = [0] * b
        for i in forced:
            masks[i] = sum(1 << k for k in adj[i])
        exact = 0
        for x in range(1 << (b-1)):
            if any(masks[i] & (x if x >> i & 1 else ~x) for i in forced):
                continue
            exact |= (1 << x.bit_count()) | (1 << (b - x.bit_count()))
            for i in forced:
                assert all(not ((x >> i ^ x >> j) & 1) for j in same[i])
                assert all((x >> i ^ x >> j) & 1 for j in opp[i])
        assert exact == sizes
        triangle = any(adj[i] & adj[j] for i in forced for j in adj[i])
        odd += not triangle and not sizes
        unbalanced += bool(sizes) and not (sizes >> 3 & 1)
        cases += 1
    return cases, odd, unbalanced


def check_loads():
    b, n = 4, 3
    cells = set(range(b))
    cases = wins = 0
    for internal in graphs(b):
        for conflict in graphs(b):
            for h in (1, 2):
                oracle = False
                for e in range(n-h, b//2+1):
                    for a in combinations(cells, e):
                        if e == 2 and a[1] in conflict[a[0]]:
                            continue
                        for d in combinations(cells - set(a), e):
                            if e == 2 and d[1] in conflict[d[0]]:
                                continue
                            rem = sorted(cells - set(a) - set(d))
                            if not rem or rem[0] in internal[rem[1]]:
                                oracle = True
                test = possible(n, h, internal, conflict)
                assert not oracle or test
                cases += 1
                wins += not test
    return cases, wins


def check_rows():
    cases = 0
    options = [{i for i in range(3) if mask >> i & 1} for mask in range(8)]
    for a in product(options, repeat=3):
        for required in options:
            best = -1
            for choices in product(*(s | {-1} for s in a)):
                rows = [r for r in choices if r >= 0]
                if len(rows) == len(set(rows)) and all(choices[x] >= 0 for x in required):
                    best = max(best, len(rows))
            for k in range(4):
                assert row_capacity(dict(enumerate(a)), required, k) == (best >= k)
                cases += 1
    return cases


if __name__ == '__main__':
    print('Conflict graphs, odd without triangles, unbalanced:', check_colors())
    print('Load problems, exclusions:', check_loads())
    print('Labeled assignments:', check_rows())
