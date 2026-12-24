"""Recount the width-bounded forms using unbounded integer polynomials."""
from collections import Counter
from itertools import combinations_with_replacement
from math import gcd, comb


def blocks(p, q):
    """Choose the next nonzero position directly, skipping zero gaps."""
    counts = Counter()
    def visit(r, i, j):
        if i + j > 9:
            return
        if not r:
            if i + j >= 5:
                counts[i, j] += 1
            return
        if i + j == 9:
            return
        k = (r & -r).bit_length() - 1
        if i + j <= 7:
            for h in range(k):
                visit(((r >> h) ^ p ^ q) >> 1, i + 1, j + 1)
        visit(((r >> k) ^ p) >> 1, i + 1, j)
        visit(((r >> k) ^ q) >> 1, i, j + 1)
    visit((p ^ q) >> 1, 1, 1)
    return counts


def number(p, q):
    types = blocks(p, q)
    answer = 0
    for parts in combinations_with_replacement(types, 4):
        if sum(a for a, _ in parts) != 12 or sum(b for _, b in parts) != 12:
            continue
        n = 1
        for t, k in Counter(parts).items():
            n *= comb(types[t] + k - 1, k)
        answer += n
    return answer


def six():
    for p in range(1, 1024, 2):
        for q in range(1, p, 2):
            if p.bit_count() + q.bit_count() == 6:
                yield p, q


def five():
    for b in range(2, 37):
        for a in range(1, b // 2 + 1):
            for c in range(1, 37):
                if gcd(a, b, c) == 1:
                    yield 1 | (1 << a) | (1 << b), 1 | (1 << c)


if __name__ == '__main__':
    for pairs, expected in [(six, (1512, 8159)), (five, (9714, 12081))]:
        freqs = Counter(number(p, q) for p, q in pairs())
        result = sum(freqs.values()), sum(k * v for k, v in freqs.items())
        assert result == expected, result
        print(pairs.__name__, result)
