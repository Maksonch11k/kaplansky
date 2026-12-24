"""Generate the marked two-generator relation table used by coverage.hpp."""
from itertools import permutations
from pathlib import Path
import argparse
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
NATIVE = ROOT / 'native'
HERE = Path(__file__).resolve().parent
LIMIT = 8


def canon(a):
    return min(d[k:] + d[:k] for d in (a, a[::-1]) for k in range(0, len(d), 2))


def packed(w):
    # w is cyclically reduced over ±1, ±2. Opposite signs must change
    # letter. Equal signs spend the extra symbol for an intervening 0.
    key = 4 + 2 * (abs(w[0]) - 1) + (w[0] < 0)
    for a, b in zip(w, w[1:]):
        if a * b < 0:
            assert a != -b
            key = key * 2 + 1
        else:
            key = key * 4 + abs(b) - 1
    return key


def build(lines):
    words, links = [], []
    for line in lines:
        a, *rest = line.split()
        if a == '*':
            words.append(rest[0])
        else:
            links.append((a, rest))
    assert len(set(words)) == len(words)
    assert max(map(len, words)) == 2 * LIMIT
    original = set(words)
    transforms = [str.maketrans('012', ''.join(p)) for p in permutations('012')]
    maps = [{w: canon(w.translate(p)) for w in words} for p in transforms]
    # Losing a mark or obtaining a proof in ANY simultaneous labelling
    # proves incompatibility. Work with full permutation orbits.
    good = [w for w in words if all(d[w] in original for d in maps)]
    ids = {w: i + 2 for i, w in enumerate(good)}
    n = len(good) + 2
    assert n < 65536
    perm = [[0, 1] + [ids[d[w]] for w in good] for d in maps]
    rep = [min((p[i], j) for j, p in enumerate(perm)) for i in range(n)]
    bases = sorted({i for i, _ in rep})
    assert {ids[w] for w, _ in links if w in ids} == set(bases[2:])
    # Two synthetic numbers. 0 rejects even alone. 1 says no information.
    row = [(1 << n) - 2 for _ in range(n)]
    row[0] = 0
    for a, others in links:
        if a not in ids:
            continue
        allowed = [ids[w] for w in others if w in ids]
        for p in perm:
            x = p[ids[a]]
            bits = 2 | (1 << x)
            for i in allowed:
                bits |= 1 << p[i]
            row[x] &= bits
    # Symmetrize after taking the intersections, using the dual rows.
    # A row is still constant under simultaneous change of marks.
    lookup = {i: j for j, i in enumerate(bases)}
    bits, stride = [], (n + 63) // 64
    for i in bases:
        marked = 0
        for j in range(n):
            if (row[j] >> i) & (row[i] >> j) & 1:
                marked |= 1 << j
        bits.extend((marked >> (64 * j)) & ((1 << 64) - 1) for j in range(stride))
    transforms = [j for i, j in rep]
    offsets = [lookup[i] for i, j in rep]
    # One direct read of the flat digit trie. Store all rotations of
    # a word and of its inverse, no probabilistic fingerprints.
    keys = [0] * (1 << (2 * LIMIT + 2))
    for w in good:
        for t in (w, w[::-1]):
            letters = [int(x) * (1 if i & 1 else -1) for i, x in enumerate(t) if x != '0']
            assert len(letters) + sum(a*b > 0 for a,b in zip(letters, letters[-1:]+letters[:-1])) == len(w)
            for j in range(len(letters)):
                key = packed(letters[j:] + letters[:j])
                assert keys[key] in (0, ids[w])
                keys[key] = ids[w]
    print('classes', len(good), 'representatives', len(bases)-2,
          'oriented words', sum(bool(k) for k in keys))
    out = ['// Generated with proofs/relations/generate.py from group tests only.',
           '#pragma once', '#include <cstdint>', 'namespace kap::relation_data {',
           f'inline constexpr int cost={2*LIMIT}, count={n}, stride={stride};']
    def emit(name, values, width, batch=22):
        out.append(f'inline constexpr uint{width}_t {name}[]={{')
        for i in range(0, len(values), batch):
            part = values[i:i+batch]
            nums = [f'0x{x:x}ull' for x in part] if width == 64 else map(str, part)
            out.append('    ' + ','.join(nums) + ',')
        out.append('};')
    emit('ids', keys, 16, 32)
    emit('move', transforms, 8)
    emit('offset', offsets, 16)
    emit('rename', [x for t in perm for x in t], 16)
    emit('pairs', bits, 64, 6)
    return '\n'.join(out + ['}', ''])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as work:
        exe = Path(work) / ('labels.exe' if os.name == 'nt' else 'labels')
        subprocess.run([os.environ.get('CXX', 'g++'), '-O3', '-DNDEBUG', '-std=c++17',
                        '-I', NATIVE, HERE/'catalogue.cpp', '-o', exe], check=True)
        result = subprocess.check_output([exe, str(LIMIT)], text=True)
        text = build(result.splitlines())
    target = NATIVE / 'relation_data.hpp'
    if args.check:
        if text != target.read_text():
            raise SystemExit('Mismatch in ' + str(target))
        print('Table reproduced exactly')
    else:
        target.write_text(text)


if __name__ == '__main__':
    main()
