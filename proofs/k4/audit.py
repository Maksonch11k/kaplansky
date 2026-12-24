from pathlib import Path
import tempfile
from check import inventory,audit,LIMIT
specs=inventory()
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)
    for j in range(3):
        part=list(specs.items())[j::3]
        (path/f'part{j}.log').write_text(''.join(f'{i} {n} {q} {r} 200 150 1 1 0 1 0.012 4 2 0 0 0 0 1 1\n' for i,(n,q,r) in part))
    assert audit(path)['complete']
    p=path/'part0.log'
    original=p.read_text()
    for i,edited in enumerate([original.split('\n',1)[1],original.replace('200',str(LIMIT),1).replace('0 1 0.012','0 0 0.012',1),original.replace('0 1 0.012','1 1 0.012',1),original.replace('1041','1042',1),original.replace('0.012','nan',1),original[:-8]]):
        p.write_text(edited)
        result=audit(path)
        assert not result['complete']
        assert result['unfinished']
        if i==1:assert result['limit']==[1041]
        if i==2:assert result['opened']==[1041]
print('Verifier catches missing, over-budget, open, mixed, NaN and truncated records')
