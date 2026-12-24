from itertools import combinations_with_replacement
cases=[L for n in range(1,7) for L in combinations_with_replacement(range(1,8),n) if sum(L)<=7]
profiles={p for a in combinations_with_replacement(cases,3)if 6<=sum(map(len,a))<=8 and sum(map(sum,a))==12 for p in a}
for p in sorted(profiles):print(len(p),*p)
