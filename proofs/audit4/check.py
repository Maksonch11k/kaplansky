from pathlib import Path
import tempfile, subprocess, sys
from itertools import combinations_with_replacement
root=Path(__file__).resolve().parents[1]
def extract(file):
    s=(root/file).read_text()
    return s[s.index(" int link[60]"):s.index(" int which[60]")]
code=extract("five/sym.cpp")
assert code==extract("four/split.cpp")
src=(Path(__file__).parent/"check.cpp.in").read_text().replace("// actual",code)
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/"audit"
    subprocess.run(["g++","-std=c++17","-O2","-x","c++","-","-o",p],input=src,text=True,check=True)
    subprocess.run([p],check=True)
for n,folder in [(7,"five"),(8,"four")]:
    jobs=set()
    for part in combinations_with_replacement(range(1,7),n):
        if sum(part)!=12: continue
        L=part[-1]
        if L>=5 or (n,L)==(7,2):
            jobs.add((n,L,0,0))
            continue
        for h in part[:-1]:
            for end in (range(2) if L%2==0 else [0]):
                b=2*h-1+end
                if (n,L,b)!=(8,3,1):
                    jobs.add((n,L,b,0))
                    continue
                for length in part:
                    for side in range(2):
                        for cat in range(2):
                            jobs.add((n,L,b,4*(length-1)+side+2*cat+1))
    logs=list((root/folder/"logs").glob("*.log"))
    actual=set()
    for p in logs:
        j=tuple(map(int,p.stem.split(".")))
        if n==7: j+=0,
        assert len(j)==4
        actual.add(j)
        status=p.read_text().split()
        assert status[5]=="complete" and status[8]=="0" and status[-2:]==["shorts","0"],p
    assert actual<=jobs
    print(folder,len(jobs),"jobs,",len(actual),"complete; pending",sorted(jobs-actual))
    if "--partial" not in sys.argv: assert actual==jobs
