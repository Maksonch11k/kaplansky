"""Short torsion certificates for the eight leaves of the independent root search."""
def normal(t):
    # x^3=s^3=z is central. Move whole cubes to the left.
    central=0
    a=[]
    for g,d in t:
        if a and a[-1][0]==g:
            d+=a.pop()[1]
        q,r=divmod(d,3)
        central+=q
        if r:
            a.append((g,r))
    return central,a

def chain(arcs):
    if len(arcs)!=3 or len(dict(arcs))!=3:
        raise ValueError('path size')
    start,=set(p for p,q in arcs)-set(q for p,q in arcs)
    path=[start]
    for _ in range(3):
        path.append(dict(arcs)[path[-1]])
    if len(set(path))!=4:
        raise ValueError('not a path')
    return path

def witness(row):
    if len(row)!=60 or sorted(row)!=list(range(60)):
        raise ValueError('bad cells')
    edges={}
    for i in range(0,60,2):
        a,b=row[i:i+2]
        if a//6==b//6 or a%6==b%6:
            raise ValueError('bad pair')
        for u,v in [(a,b),(b,a)]:
            edges.setdefault((u//6,v//6),[]).append((u%6,v%6))
    # x=b1*b0^-1, s=b0*b2^-1. Normalize the common start to 1.
    cx=chain(edges[1,0])
    cs=chain(edges[0,2])
    if cx[0]!=cs[0] or cx[-1]!=cs[-1] or set(cx+cs)!=set(range(6)):
        raise ValueError('incompatible paths')
    rows={r:('x',i) for i,r in enumerate(cx)}
    rows.update({r:('s',i) for i,r in enumerate(cs)})
    for cycle in [[0,1,3,5,4,2,0],[0,1,3,5,7,9,8,6,4,2,0]]:
        w=[]
        for k,(i,j) in enumerate(zip(cycle,cycle[1:])):
            if (i,j) not in edges:
                break
            p,q=edges[i,j][0]
            y,d=rows[q]
            w=[(y,-d),rows[p]]+w
            if k==1 and normal(w)!=normal([('s',1),('x',1)]):
                raise ValueError('prefix')
        else:
            for n in (3,5):
                if normal(w)==normal([('s',1),('x',1)]*n):
                    return cx,cs,cycle,n
    raise ValueError('power not found')

def check(output):
    rows=[[int(z) for z in line.split()[1:]] for line in output.splitlines() if line.startswith('MATCH ')]
    if len(rows)!=8:
        raise ValueError('expected eight')
    for i,row in enumerate(rows):
        cx,cs,cycle,n=witness(row)
        print('certificate',i+1,cx,cs,cycle,'power',n)
    print('POWERS OK')
if __name__=='__main__':
    import sys
    check(sys.stdin.read())
