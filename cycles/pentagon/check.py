import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parent
cp=lambda name:str(root/name)
env=dict(os.environ,PYTHONHASHSEED="0",PYTHONDONTWRITEBYTECODE="1")
with tempfile.TemporaryDirectory(dir=root) as work:
    def run(*cmd):
        return subprocess.check_output(cmd,cwd=work,env=env)
    lines=[]
    for f in ["cycle4.py","shortq.py"]:
        lines.append(run(sys.executable,"-B",cp(f)).decode().strip())
    for n,size in [(11,84),(12,1380),(13,37608)]:
        b=run(sys.executable,"-B",cp("small5.py"),str(n))
        if len(b.splitlines())!=size:raise ValueError(n)
        lines.append(f"s{n} {size} {hashlib.sha256(b).hexdigest()}")
        (Path(work)/f"s{n}").write_bytes(b)
    lines.append(run(sys.executable,"-B",cp("ori.py")).decode().strip())
    run(os.environ.get("CXX","g++"),"-std=c++17","-O2",cp("cycle5_id.cpp"),"-o","checkid")
    lines.append(run("./checkid").decode().strip())
    out="\n".join(lines)+"\n"
    print(out,end="")
    if out!=(root/"expected.txt").read_text():
        raise SystemExit("Unexpected output")
