"""Автономные проверки необходимых условий, Python 3.10+, без зависимостей."""
from itertools import combinations, product
from functools import lru_cache


def lower(n):
    """Монотонная оценка для точного размера либо верхней границы."""
    assert n >= 3
    return (19 if n == 3 else 14 if n == 4 else max(16 - n,
            5 if n <= 13 else 4 if n <= 18 else 3))


def exact_lower(n):
    a = lower(n)
    return a + (a & n & 1)


def xor_reject(D, m):
    """D[i][j] — номера доказанных классов A_i^{-1} A_j."""
    n = len(D)
    masks = []
    for row in D:
        z = 0
        for u in row:
            z ^= 1 << u
        masks.append(z)
    for count in range(2, min(n + 1, exact_lower(n))):
        for S in combinations(range(n), count):
            w = 0
            for i in S:
                w ^= masks[i]
            if w.bit_count() < exact_lower(m):
                return S, w.bit_count()
    return None


def component_upper(adj, active):
    """Верхняя граница числа вершин, покрытых паросочетанием."""
    unseen, total = set(active), 0
    while unseen:
        start = unseen.pop()
        color = {start: 0}
        stack = [start]
        bip = True
        while stack:
            u = stack.pop()
            for v in adj[u]:
                if v in unseen:
                    unseen.remove(v)
                    color[v] = color[u] ^ 1
                    stack.append(v)
                elif v in color and color[v] == color[u]:
                    bip = False
        k = sum(color.values())
        total += 2 * (min(k, len(color) - k) if bip else len(color) // 2)
    return total


def deficient(adj, spare):
    V = set(range(len(adj)))
    for X in [set()] + [{v} for v in V]:
        if component_upper(adj, V - X) + 2 * len(X) + spare < len(V):
            return True
    return False


def last_column_possible(rows, cells, forced, allowed):
    """Последний столбец. allowed[r] — допустимые старые клетки."""
    # Добавляем фиктивные места для тех, кого может закрыть старый столбец.
    if len(cells) < len(rows):
        return False
    choices = [set(allowed[r]) & cells for r in rows]
    choices += [cells - forced] * (len(cells) - len(rows))
    owner = {}

    def augment(i, seen):
        for u in choices[i] - seen:
            seen.add(u)
            if u not in owner or augment(owner[u], seen):
                owner[u] = i
                return True
        return False

    return all(augment(i, set()) for i in range(len(choices)))


def check_graphs():
    cases, wins = 0, 0
    for n in range(1, 6):
        vertices = frozenset(range(n))
        pairs = list(combinations(vertices, 2))
        for mask in range(1 << len(pairs)):
            adj = [set() for _ in vertices]
            for j, (u, v) in enumerate(pairs):
                if mask >> j & 1:
                    adj[u].add(v)
                    adj[v].add(u)

            @lru_cache(None)
            def covered(V):
                if not V:
                    return 0
                u = min(V)
                return max([covered(V - {u})] + [
                    2 + covered(V - {u, v}) for v in adj[u] & V])

            spare = n - covered(vertices)
            assert not deficient(adj, spare)
            if spare >= 2 and sum(not a for a in adj) <= spare - 2:
                wins += deficient(adj, spare - 2)
            cases += 1
    return cases, wins


def check_last():
    cases = 0
    rows = range(2)
    cells = set(range(4))
    subsets = [{v for v in cells if k >> v & 1} for k in range(16)]
    for A, B, F in product(subsets, repeat=3):
        oracle = any(u != v and F <= {u, v} for u in A for v in B)
        assert last_column_possible(rows, cells, F, [A, B]) == oracle
        cases += 1
    return cases


def check_xor():
    assert [exact_lower(i) for i in range(3, 21)] == [
        20, 14, 12, 10, 10, 8, 8, 6, 6, 5, 6, 4, 4, 4, 4, 4, 4, 3]
    A = [0, 1, 2, 3, 5, 8]
    D = [[b - a + 8 for b in A] for a in A]
    witness = xor_reject(D, 10)
    assert witness and len(witness[0]) >= 3 and witness[1] < 6
    cases = 0
    for A in combinations(range(9), 5):
        for size in (2, 3, 4):
            for S in combinations(A, size):
                exact = tentative = 0
                for a, b in product(S, A):
                    d = b - a + 9
                    exact ^= 1 << d
                    tentative ^= 1 << (d if a % 2 == 0 else d + 20 * a)
                assert 0 < exact.bit_count() <= tentative.bit_count()
                cases += 1
    return cases, witness


if __name__ == '__main__':
    print('Графы и улучшения над подсчётом концов', check_graphs())
    print('Задачи последнего столбца', check_last())
    print('Суммы сдвигов и свидетель', check_xor())
