import itertools as I
from pathlib import Path
def parse(s):
    a=list(map(int,s.strip()))
    assert len(a)==32
    return [a[i:i+4] for i in range(0,len(a),4)]

def canon(E):
    D=[sum(v in w[:2]for w in E)for v in range(7)]
    out=[]
    for p in I.permutations(range(7)):
        if any(D[i]!=D[p[i]]for i in range(7)):continue
        for c in I.permutations(range(3)):
            out.append(tuple(sorted(min((p[i],p[j],c[a],c[b]),(p[j],p[i],c[b],c[a]))for i,j,a,b in E)))
    return min(out)

def red(x):
    z=[]
    for i in x:
        if z and z[-1]==-i:z.pop()
        else:z.append(i)
    return z
def inv(x):return [-i for i in x[::-1]]

def assign(E):
    P=[None]*7;P[0]=[]
    C=[[],[1],[2]]
    for _ in range(7):
        for i,j,a,b in E:
            if P[i]!=None and P[j]==None:P[j]=red(P[i]+C[a]+inv(C[b]))
            if P[j]!=None and P[i]==None:P[i]=red(P[j]+C[b]+inv(C[a]))
    assert None not in P
    R=[]
    for i,j,a,b in E:
        r=red(P[i]+C[a]+inv(C[b])+inv(P[j]))
        if r:R.append(r)
    return P,C,R

def convert(E):
    P,C,R=assign(E)
    for p in P:
        U=[red(inv(p)+w) for w in P]
        for x in [1,-1]:
            for y in [2,-2]:
                if [x] in U and [y] in U:
                    def f(a):return a*(x if abs(a)==1 else y//2)
                    return [*[a for i,j,u,v in E for a in (u,v,i,j)],*[t for w in U+C+R for t in (len(w),*map(f,w))]]

raw=Path('open').read_text().splitlines()
assert raw.pop()=='8244 22' and len(raw)==22
blocks={}
for i,s in enumerate(raw):blocks.setdefault(canon(parse(s)),[]).append(i)
tasks=[]
def show(w):return ''.join('.yzZY'[a] for a in w) or '.'
manual={
    5: '. Y yZ z YY Yz zzY ; yZZyy YzzyZZ',
    12: '. YzY Y y zY YzYY YzYz ; yzyyZy zYzYZyZy',
    13: '. YzY Y yZ zY YzYZ YzYz ; yZyzyZy zYzYZyZy',
    16: '. YY Y yZ zY YYz YYZ ; yZZZyy zYzYzyy',
}
seen=set()
for L in blocks.values():
    if set(L)&manual.keys():
        i,=set(L)&manual.keys()
        P,C,R=assign(parse(raw[i]))
        assert ' '.join([*map(show,P),';',*map(show,R)])==manual[i]
        print(L,'-> manual',i,manual[i])
        seen.add(i)
        continue
    for i in L:
        z=convert(parse(raw[i]))
        if z:
            tasks.append([i,2,3,8,0,*z])
            print(L,'->',i)
            break
    else:raise RuntimeError('missing anchors')
assert seen==manual.keys()
with open('inputs','w') as stream:
    for job in sorted(tasks):print(*job,file=stream)
