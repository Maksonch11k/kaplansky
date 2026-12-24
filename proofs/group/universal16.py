"""Long internal progression plus a singleton at second weight 16."""
from grid16 import pieces, plans, boundary, arrangements, match


def trials(support, d):
    for r in range(4, len(support)+1):
        for data in arrangements(support, r, d):
            if any(max(len(z), len(v)) >= r for z, v, _ in data):
                continue
            out = sorted(len(a) for z, v, _ in data for a in z.values())
            inc = sorted(len(a) for z, v, _ in data for a in v.values())
            if out != inc:
                continue
            if all(len(z)+len(v) < r for z, v, _ in data):
                yield -1, data
            if d == 2 or (d == 3 and r == 4):
                continue
            for c in range(d):
                deg = [len({(i+c) % d for i in z} | set(v)) for z, v, _ in data]
                if min(deg) >= 2 and max(deg) < r and sum(deg) % 2 == 0:
                    yield c, data


def small(shapes, multisets):
    for d in range(2, 44):
        tests = 0
        for ell in (range(d) if d < 14 else (0, 1, d-1)):
            # Use a large formal length congruent to ell to preserve the
            # coordinate order. The matching test uses only identity of forms.
            length = ell+100*d
            labels = {p: [sorted(i+length*j for i, j in B) for B in boundary(p)]
                      for p in shapes}
            need = {p: max(len({i % d for i in z}) for z in pair)
                    for p, pair in labels.items()}
            if d == 43:
                # If two pieces merge, some single piece must already
                # use both directions to the same neighbor.
                degree = {p: sum(len({i % d for i in z}) for z in pair)
                          for p, pair in labels.items()}
                for ps in multisets:
                    if max(degree[p] for p in ps) < len(ps)-1:
                        raise RuntimeError(("unbounded offset", ell, ps))
            for ps in multisets:
                if any(need[p] >= len(ps) for p in ps):
                    continue
                support = [labels[p] for p in ps]
                for c, data in trials(support, d):
                    tests += 1
                    if match(d, c, data, symbolic=True):
                        raise RuntimeError(("unresolved", d, ell, ps, c, data))
        print("d", d, "trials", tests)


def lines():
    """All possible short kernel vectors for d >= 14 and ell != 0,+-1."""
    vectors = [(i, j) for i in range(-6, 7) for j in range(1, 7-abs(i))]
    types = {frozenset()}
    for d in range(14, 37):
        for ell in range(2, d-1):
            types.add(frozenset((i, j) for i, j in vectors if (i+j*ell) % d == 0))
    for i, j in vectors:
        if j == 1 and abs(i) <= 1:
            continue
        types.add(frozenset((i*k, j*k) for k in range(1, 6//(abs(i)+j)+1)))
    return types


def sizes(B, eq):
    out, seen = [], set()
    for i, j in sorted(B, key=lambda x: x[1]):
        if (i, j) in seen:
            continue
        part = {(i, j)} | {(i+x, j+y) for x, y in eq if (i+x, j+y) in B}
        seen |= part
        out.append(len(part))
    return sorted(out)


def passes(ps, sig):
    r = len(ps)
    z, v = zip(*(sig[p] for p in ps))
    if max(map(len, z+v)) >= r or sorted(sum(z, [])) != sorted(sum(v, [])):
        return False
    for i in range(r):
        for u, w in [(z, v), (v, z)]:
            # Distinct directions use distinct neighbors.
            for a in set(u[i]):
                if u[i].count(a) > sum(a in w[j] for j in range(r) if j != i):
                    return False
            # Every saturated vertex requires incidence with i.
            if len(u[i]) < sum(len(w[j]) == r-1 for j in range(r) if j != i):
                return False
    return True


def large(shapes, multisets):
    many = [p for p in multisets if len(p) >= 5]
    for eq in lines():
        sig = {p: [sizes(B, eq) for B in boundary(p)] for p in shapes}
        for p, (u, v) in sig.items():
            if len(p) > 1 and max(len(u), len(v)) <= 3:
                raise RuntimeError(("four classes", eq, p))
        for ps in many:
            if len(ps) == 6 and all(max(map(len, sig[q])) <= 4 for q in ps):
                raise RuntimeError(("five classes with merger", eq, ps))
            if passes(ps, sig):
                raise RuntimeError(("distinct classes", eq, ps))
    print("short kernel types", len(lines()))


if __name__ == "__main__":
    shapes = [p for p, _, _ in pieces()]
    multisets = list(plans())
    print("shapes", len(shapes), "plans", len(multisets))
    large(shapes, multisets)
    small(shapes, multisets)
    print("unresolved", 0)
