"""Автономные арифметические проверки лемм о путях. Нужен Python ≥ 3.10."""
from itertools import product
import unittest


def interval(length):
    return (1 << length) - 1


def multiply(a, b):
    """Произведение полиномов над F₂ без переносов."""
    result = 0
    while b:
        if b & 1:
            result ^= a
        b >>= 1
        a <<= 1
    return result


def weight(d, k):
    return max(d, k) if min(d, k) % 2 else min(d, k)


def compositions(total, size):
    """Все упорядоченные композиции из положительных частей."""
    if size == 1:
        yield (total,)
        return
    for head in range(1, total - size + 2):
        for tail in compositions(total - head, size - 1):
            yield (head,) + tail


class Chains(unittest.TestCase):
    def test_intervals(self):
        for d in range(1, 65):
            for k in range(1, 65):
                actual = multiply(interval(d), interval(k)).bit_count()
                self.assertEqual(actual, weight(d, k))
                if k % d == 0:
                    blocks = sum(1 << i for i in range(0, k, d))
                    self.assertEqual(multiply(blocks, interval(d)), interval(k))

    def test_bounds(self):
        # Случаи с одной доказанной стрелкой и несколькими стрелками.
        for d in range(2, 33):
            for m in range(2, 33):
                self.assertEqual(weight(d, 2) + (m - 2) * weight(d, 1),
                                 d * (m - 2) + 2)
        self.assertLess(sum(weight(2, k) for k in (2,) + (1,) * 8), 20)
        self.assertLess(sum(weight(2, k) for k in (2, 1, 1, 1)), 10)
        self.assertEqual(sum(weight(2, k) for k in (1,) * 10), 20)
        # Не исключаем равенство с нижней границей.
        self.assertEqual(sum(weight(2, k) for k in (2, 2, 1, 1, 1)), 10)

    def test_single_orbit(self):
        # Произвольные наборы W в окне. Проверяем число цепей и их вес.
        for length in range(3, 10):
            for w in range(1, 1 << 12, 2):
                z = w ^ (w << 1)
                v = w ^ (w << length)
                self.assertEqual(multiply(interval(length), z), v)
                a, b = z.bit_count() // 2, v.bit_count() // 2
                if b < length:
                    self.assertLessEqual(w.bit_count(), a * b)
                if w.bit_count() % 2:
                    self.assertGreaterEqual(multiply(interval(length), w).bit_count(),
                                            length)
        # Условие b < l существенно.
        w = interval(9)
        self.assertGreater(w.bit_count(),
                           ((w ^ (w << 1)).bit_count() // 2) *
                           ((w ^ (w << 3)).bit_count() // 2))

    def test_profiles(self):
        remaining = set()
        for total in range(4, 8):
            for r in range(4, total + 1):
                variants = list(compositions(total, r))
                for aa, bb in product(variants, repeat=2):
                    pairs = tuple(sorted(zip(aa, bb)))
                    bound = sum(a * b for a, b in pairs)
                    self.assertLessEqual(bound, (total - r + 1) ** 2 + r - 1)
                    if bound >= 14 and all(a + b < total for a, b in pairs):
                        self.assertEqual((total, r), (7, 4))
                        remaining.add(pairs)
        self.assertEqual(remaining, {
            ((1, 1), (1, 1), (2, 2), (3, 3)),
            ((1, 1), (1, 1), (2, 3), (3, 2)),
            ((1, 1), (1, 2), (2, 1), (3, 3)),
        })

    def test_rectangle(self):
        # Независимо задаём по три отрезка шага l с произвольными началами.
        # Смещения до 5, длины до 3, три последовательных остатка.
        seen = set()
        spans = [interval(k) << h for h in range(6) for k in (1, 2, 3)]
        for columns in product(spans, repeat=3):
            size = sum(c.bit_count() for c in columns)
            if size not in (6, 8, 9):
                continue
            for length in (6, 7, 8, 11):
                w = sum(1 << (length * h + j)
                        for j, c in enumerate(columns)
                        for h in range(c.bit_length()) if c & (1 << h))
                a = (w ^ (w << 1)).bit_count() // 2
                if size < 3 * a - 1:
                    continue
                seen.add((size, a))
                v = w ^ (w << length)
                points = [i for i in range(v.bit_length()) if v & (1 << i)]
                self.assertEqual(len(points), 6)
                for d in range(3, v.bit_length() + 1):
                    residues = [i % d for i in points]
                    self.assertLessEqual(max(map(residues.count, residues)),
                                         2 + (size < 3 * a))
        self.assertEqual(seen, {(6, 2), (8, 3), (9, 3)})


if __name__ == "__main__":
    unittest.main(verbosity=2)
