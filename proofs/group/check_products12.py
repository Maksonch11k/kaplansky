"""Independent direct multiplication check of the sparse-product classification."""
from collections import defaultdict
from itertools import combinations, product
from math import gcd

from products12 import clean, gen


def bits(indices):
    return sum(1 << i for i in indices)


def products(a, b, limit):
    result = defaultdict(list)
    for left in combinations(range(1, limit + 1), a - 1):
        x = bits((0,) + left)
        for right in combinations(range(1, limit + 1), b - 1):
            p = x
            for j in right:
                p ^= x << j
            result[p].append(((0,) + left, (0,) + right))
    return result


def direct(a, b, limit):
    first = products(a, a, limit)
    second = first if a == b else products(b, b, limit)
    for p in first.keys() & second.keys():
        for x, y in product(first[p], second[p]):
            if a == b and x[0] in y:
                continue
            if gcd(*(k for row in x + y for k in row)) == 1:
                yield x + y


def predicted(a, b, limit):
    forms = {p for p in gen(a, b) if clean(p)}
    for p in forms:
        dim = len(p[0][0])
        for pars in product(range(1, limit + 1), repeat=dim):
            if gcd(*pars) != 1:
                continue
            q = tuple(tuple(sum(i * j for i, j in zip(row, pars))
                            for row in factor) for factor in p)
            if any(row[-1] > limit or any(i >= j for i, j in zip(row, row[1:]))
                   for row in q):
                continue
            yield q


if __name__ == '__main__':
    for a, b in ((3, 3), (4, 2)):
        real = set(direct(a, b, 13))
        forecast = set(predicted(a, b, 13))
        assert real == forecast, (real - forecast, forecast - real)
        print(a, b, len(real))
