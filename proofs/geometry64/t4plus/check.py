"""Audit the shards against a verified catalogue and native source snapshot."""
from pathlib import Path
import re,sys,hashlib,subprocess
from collections import Counter
if __debug__ is False: raise RuntimeError("Run without -O")
here=Path(__file__).resolve().parent
large=True
out=Path(sys.argv[1]) if len(sys.argv)>1 else here/('result' if large else 'run')
for row in (here/'source.sha256').read_text().splitlines():
    h,f=row.split('  ',1)
    if hashlib.sha256((here/f).read_bytes()).hexdigest()!=h:raise RuntimeError('Source mismatch '+f)
for script in ([['verify.py','narrow']] if large else [['shapes.py'],['inputs.py']]):
    subprocess.run([sys.executable,'-B']+script,cwd=here,check=True)
visits=cores=0
cpu=0.
shards=48 if large else 16
for root,aut,expected in [(28894,72,180132),(29327,12,656472),(31307,8,223387),(32530,2,151121)]:
    path=here/(('narrow-' if large else '')+str(root)+'.txt')
    npaths=len(path.read_text().splitlines())
    hist=Counter()
    for i in range(shards):
        prefix=out/f'{root}-{i}'
        assert prefix.with_suffix('.status').read_text().strip()=='0',prefix
        assert prefix.with_suffix('.bin').stat().st_size==0,prefix
        lines=prefix.with_suffix('.log').read_text().splitlines()
        assert len(lines)>31 and re.fullmatch(fr'paths {npaths} nodes [1-9]\d*',lines[0]),prefix
        match=re.fullmatch(fr'k 6 L 30 aut {aut} tested (\d+) left 0 cpu ([0-9.e+-]+) cores (\d+) done 1',lines[-31])
        assert match,prefix
        v,t,num=match.groups()
        records=[]
        for d,line in enumerate(lines[-30:],1):
            numbers=line.split()
            assert int(numbers[0])==d and numbers[2::2]==['canon','pass','group','shift','repeat','HLT']
            stats=list(map(int,numbers[1::2]))
            assert min(stats)>=0 and stats[1]<=stats[0] and stats[1]>=sum(stats[2:]) and stats[5]==0
            records.append(stats)
            if stats[2]:hist[d]+=stats[2]
        assert records[0][:3]==[1,1,1] and sum(x[1] for x in records)==int(v)
        assert records[8][2]==int(num) and records[-1][2]==0
        visits+=int(v); cores+=int(num);cpu+=float(t)
    assert hist[9]>0 and (expected is None or hist[9]==expected),(root,hist[9])
    print(root,npaths,'paths',hist[9],'cores, deepest survivors at',max(hist))
print('COMPLETE',visits,'visits',cores,'labelled six-column prefixes, 0 open,',round(cpu,3),'CPU seconds')
