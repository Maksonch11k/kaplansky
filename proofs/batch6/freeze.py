from pathlib import Path
import subprocess,hashlib
source=Path('../../../dense_6x10/general_turbo63_release')
expected={name:digest for digest,name in [x.split(maxsplit=1) for x in (source/'SHA256SUMS').read_text().splitlines()]}
out=Path('frozen63')
out.mkdir(exist_ok=True)
cmd=['g++','-MM','-std=c++17','-I'+str(source/'native'),'residual.cpp']
names=sorted(s for s in subprocess.check_output(cmd,text=True).split()if s.endswith('.hpp'))
assert len(names)==13
with open('frozen63.sha256','w') as f:
 for name in names:
    p=Path(name)
    data=p.read_bytes()
    sig=hashlib.sha256(data).hexdigest()
    assert sig==expected['native/'+p.name],p.name
    q=out/p.name;q.write_bytes(data)
    print(sig,'',q,file=f)

