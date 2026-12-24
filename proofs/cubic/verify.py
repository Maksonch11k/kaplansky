"""Regenerate the admissible cycles and local neighbourhoods without running DFS."""
from functools import lru_cache
import itertools as it
import re
import sys
import subprocess
from collections import defaultdict
from pathlib import Path

PERMS = list(it.permutations("012"))


def transform(word, perm):
    direct = "".join(perm[int(x)] for x in word)
    return min(d[k:] + d[:k] for d in (direct, direct[::-1]) for k in range(0, len(d), 2))


def orbit(word):
    return {transform(word, p) for p in PERMS}


def relations(checker):
    # All tests use a second program linked against the normal group engine.
    raw = subprocess.check_output([checker], text=True)
    words = set()
    links = []
    for line in raw.splitlines():
        a, *rest = line.split()
        if a == "*":
            words.add(rest[0])
        else:
            links.append((a, rest))
    if any(len(w) < 8 for w in words):
        raise ValueError("parallel edge or triangle has not been disproved")
    # Any word in a true solution survives every relabelling.
    good = {w for w in words if orbit(w) <= words}
    adjacent = {}
    order = []
    for a, other in links:
        if a not in good:
            continue
        order.append(a)
        for perm in PERMS:
            x = transform(a, perm)
            y = {transform(b, perm) for b in other}
            adjacent[x] = adjacent.get(x, good) & y
    if set(adjacent) != {w for w in good if len(w) <= 12}:
        raise ValueError("incomplete set of primary cycles")
    return adjacent, order


def exact_sets(adjacent, order):
    # Independent exhaustive enumeration. Unlike maximal-clique algorithms
    # this generates every compatible set directly, including singletons.
    def visit(path, tail):
        yield tuple(path)
        for i, b in enumerate(tail):
            yield from visit(path+[b], [c for c in tail[i+1:]
                                       if c in adjacent[b] and b in adjacent[c]])
    remaining = set(adjacent)
    for a in order:
        tail = sorted(b for b in remaining & adjacent[a] if b != a and a in adjacent[b])
        yield from visit([a], tail)
        remaining -= orbit(a)
    if remaining:
        raise ValueError("unvisited cycle classes")


STARS = list(it.product((1, 2), (0, 2), (0, 1)))
NEIGHBOURHOODS = [(s, *ss) for s in STARS
                  for ss in it.product(*[[t for t in STARS if t[q] == p]
                                         for p, q in enumerate(s)])]


@lru_cache(maxsize=None)
def pairs(c):
    w = list(map(int, c))
    return [((w[i-1], w[i-2]), (w[i], w[i+1])) for i in range(0, len(w), 2)]


@lru_cache(maxsize=None)
def fits(t, c, i):
    # The central star follows both edges at position i. Its two neighbours
    # agree with the paths on the corresponding sides of the cycle.
    seq = pairs(c)
    for p, q in seq[i]:
        if t[0][p] != q:
            return False
    for side, step in ((0, -1), (1, 1)):
        p = seq[i][side][0]
        if any(t[p+1][r] != s for r, s in seq[(i+step) % len(seq)]):
            return False
    return True


@lru_cache(maxsize=None)
def neighbour(label, row):
    c, i = label
    left, right = pairs(c)[i]
    if left[0] == row:
        return c, (i-1) % (len(c)//2)
    if right[0] == row:
        return c, (i+1) % (len(c)//2)
    return None


def propagate(required, optional, m=20):
    places = [(c, i) for c in set(required) | optional for i in range(len(c)//2)]
    alive = {t: {x for x in places if fits(t, *x)} for t in NEIGHBOURHOODS}
    while True:
        union = set().union(*alive.values())
        if any((c, i) not in union for c in required for i in range(len(c)//2)):
            return None
        by_pair = defaultdict(list)
        near = defaultdict(int)
        for t, labels in alive.items():
            for p, r in enumerate(t[1:]):
                key = (t[0], r)
                by_pair[key].append(t)
                count = sum(len(x[0]) == 8 and neighbour(x, p) is None for x in labels)
                near[key] = max(near[key], count)
        weights = {8: 4, 10: 2, 12: 1, 14: 0}
        degree = {t: sum(weights[len(c)] for c, i in xs) +
                  sum(near[r, t[0]] for r in t[1:]) for t, xs in alive.items()}
        updated = {}
        for t, labels in alive.items():
            if degree[t] < 22-m:
                continue
            live = labels.copy()
            f = t[0]
            for p, g in enumerate(t[1:]):
                along = {x: neighbour(x, p) for x in labels if neighbour(x, p) is not None}
                any_edge = False
                viable = set()
                for other in by_pair[g, f]:
                    if other[1+f[p]] != f or degree[other] < 22-m:
                        continue
                    shared = {x for x, y in along.items() if y in alive[other]}
                    rhs = degree[t] - near[g, f] + degree[other] - near[f, g]
                    if rhs + sum(len(c) == 14 for c, i in shared) < 30-m:
                        continue
                    any_edge = True
                    viable.update(shared)
                if not any_edge:
                    break
                live.difference_update(set(along) - viable)
            else:
                updated[t] = live
        if updated == alive:
            return ({c for c in optional if all((c, i) in union for i in range(7))}, set(alive))
        alive = updated


def template_code(t):
    # Projection coordinates are encoded independently of the C++ traversal.
    code = 0
    for star in reversed(t):
        for p in (2, 1, 0):
            code = 3*code + 1 + sorted({0, 1, 2}-{p}).index(star[p])
    return code


def unpack(header):
    raw = Path(header).read_text().split("data[]={")[1].split("};")[0]
    values = list(map(int, re.findall(r"\d+", raw)))
    if values[:2] != [1, 20] or values[-1] != 0:
        raise ValueError("invalid format")
    k = 2
    table = {}
    while k < len(values)-1:
        required, total, size = values[k:k+3]
        k += 3
        words = []
        for x in values[k:k+total]:
            letters = ""
            while x > 1:
                letters = str(x % 3) + letters
                x //= 3
            if x != 1:
                raise ValueError("invalid packed cycle")
            words.append(letters)
        k += total
        table[tuple(words[:required])] = (set(words[required:]), set(values[k:k+size]))
        k += size
    if k != len(values)-1:
        raise ValueError("truncated table")
    return table


def main():
    adjacent, order = relations(sys.argv[1])
    stored = unpack(sys.argv[2] if len(sys.argv)>2 else "cubic_data.hpp")
    count = 0
    survivors = {}
    for required in exact_sets(adjacent, order):
        count += 1
        optional = {b for b in set.intersection(*(adjacent[a] for a in required)) if len(b)==14}
        result = propagate(required, optional)
        if result is None:
            continue
        words, templates = result
        survivors[required] = (words, {template_code(t) for t in templates})
        if required not in stored:
            raise ValueError(("missing required set", required))
        if not (words <= stored[required][0] and survivors[required][1] <= stored[required][1]):
            raise ValueError(("missing neighbourhood or optional cycle", required,
                              words - stored[required][0], survivors[required][1] - stored[required][1]))
    print("short labels", len(adjacent), "orbits", len(order), "compatible sets", count,
          "surviving sets", len(survivors), "templates", sum(len(t) for w, t in survivors.values()),
          "exact match", stored==survivors)
    if len(sys.argv)>3:
        with open(sys.argv[3],"w") as out:
            for a,(w,t) in sorted(survivors.items()):
                print(len(a),len(a)+len(w),len(t),*a,*sorted(w),*sorted(t),file=out)


if __name__ == "__main__":
    main()
