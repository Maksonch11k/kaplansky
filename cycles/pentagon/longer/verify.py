import os
import subprocess
import sys
import tempfile
from pathlib import Path
from read5 import counts

expected={
    30:(3,32,[(-2,4),(-1,8),(30,20)]),
    32:(19,24,[(-1,10),(30,14)]),
    34:(110,62,[(-1,30),(30,31),(36,1)]),
    36:(1667,338,[(-3,4),(-2,29),(-1,124),(24,1),(30,60),(36,96),(40,14),(48,6),(54,4)])
}
root=Path(__file__).resolve().parent
def run():
    if not __debug__:raise SystemExit("Do not disable assertions")
    with tempfile.TemporaryDirectory(dir=root) as work:
        exe=Path(work)/"dsu"
        subprocess.run([os.environ.get("CXX","g++"),"-std=c++17","-O3",root/"dsu5.cpp","-o",exe],check=True)
        for m in expected:
            rows=subprocess.check_output([sys.executable,"-B",root/"fastpack.py",str(m)])
            assert len(rows.splitlines())==expected[m][0]
            print(m,"profiles",len(rows.splitlines()),flush=True)
            data=subprocess.run([exe],input=rows,capture_output=True,check=True)
            print(data.stderr.decode().splitlines()[-1],flush=True)
            assert len(data.stderr.splitlines())==len(rows.splitlines())
            path=Path(work)/"tables"
            path.write_bytes(data.stdout)
            answer=(len(rows.splitlines()),len(data.stdout.splitlines()),counts(path))
            print(m,answer,flush=True)
            assert answer==expected[m]
if __name__=="__main__":
    run()
