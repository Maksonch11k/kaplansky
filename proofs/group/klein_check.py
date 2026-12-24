"""Verify the coordinate identities and finite cases in MIDPOINTS5_RU.md."""
from itertools import product


def multiply(g, h):
    a, b = g
    c, d = h
    return a+(-c if b % 2 else c), b+d


def position(g):
    i, power = g
    j, odd = divmod(power, 2)
    if odd:
        return -i-j, 1-i+j
    return i-j, i+j


def element(u, v):
    if (u+v) % 2:
        return (1-u-v)//2, v-u
    return (u+v)//2, v-u


def direction(g, k, h):
    i, p = g
    return ((k-i) if p % 2 else i) % h


def check():
    cases = 0
    for u, v in product(range(-7, 8), repeat=2):
        g = element(u, v)
        assert position(g) == (u, v)
        terms = [(0, 0), (0, 2), (0, 1), (1, 1)]
        assert {position(multiply(a, g)) for a in terms} == {
            (u, v), (u-1, v), (u, v+1), (u-1, v+1)}
        odd = (u+v) % 2
        assert position(multiply((odd, -1), g)) == (u+1, v)
        assert position(multiply((odd, 1), g)) == (u, v+1)
        cases += 1
    print("grid identities", cases)
    cases = 0
    for h in range(3, 10):
        possible = set()
        for k, shift, even in product(range(h), range(h), [0, 1]):
            for a, b in product(range(1, 11), repeat=2):
                if a*b > 10:
                    continue
                p = (shift, even)
                labels = {direction(multiply(p, element(i, j)), k, h)
                          for i in range(a) for j in range(b)}
                labels.update(direction(element(i, j), k, h)
                              for i in (-1, a-1) for j in (0, b))
                if len(labels) <= 2:
                    possible.add(a*b)
                cases += 1
        assert possible <= {1, 2, 3, 4, 6}
        assert h == 3 or not any(sum(z) == 12 for z in product(possible, repeat=3))
    print("finite samples of coset constraints", cases)


if __name__ == "__main__":
    check()
