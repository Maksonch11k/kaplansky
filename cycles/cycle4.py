from itertools import permutations, product

def forms(pairs):
    for s in permutations(range(3)):
        for i in range(4):
            for d in (1, -1):
                u = [tuple(s[k] for k in pairs[(i+j*d) % 4][::d]) for j in range(4)]
                yield "".join(str(x) for h in u[:3]+[u[3][::-1]] for x in h)

S = set()
for pairs in product(permutations(range(3), 2), repeat=4):
    if any(pairs[i][0] == pairs[i-1][1] for i in range(4)):
        continue
    S.add(min(forms(pairs)))
for w in sorted(S):
    indices = [6, 7, 5, 4, 3, 2, 1, 0]
    r = "".join((" XY" if i % 2 == 0 else " xy")[int(w[j])] for i, j in enumerate(indices))
    print(w, r.replace(" ", ""))
assert len(S) == 10
for n in range(3, 7):
    for w in map("".join, product("rs", repeat=n)):
        v = w.translate(str.maketrans("rs", "sr"))
        if w == min(u[i:]+u[:i] for u in (w, v, w[::-1], v[::-1]) for i in range(n)):
            print(w)
res = []
for t in range(2, 21, 2):
    for s in range(21-t):
        N = s+t
        if 3*s > 2*t or N*t < 22*t-6*s-min(2*t,4*s):
            continue
        if 2*s > 3*(40-2*N):
            continue
        res.append((t, s))
print(res)
assert res == [(12, 6)]
