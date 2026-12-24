"""Audit saved results and regenerate DFS inputs, without repeating DFS."""
from pathlib import Path
import tempfile,subprocess,sys,hashlib
def run(*a):
 subprocess.run([sys.executable,'-B',*a],cwd=root,check=True)
root=Path(__file__).resolve().parent
if not __debug__:raise SystemExit('Python assertions must be enabled')
for l in (root/'manifest.sha256').read_text().splitlines():
 expected,name=l.split('  ',1)
 assert hashlib.sha256((root/name).read_bytes()).hexdigest()==expected,name
print('SHA-256 OK',flush=True)
run('verify_double.py')
run('verify_lone.py')
logs=root/'logs'
with tempfile.TemporaryDirectory()as out:
 p=Path(out)
 for f in ('double.raw','reroot.raw','commute-covers.log'):
  (p/f).write_bytes((logs/f).read_bytes())
 run('assemble.py',out)
 assert (p/'cert.raw').read_bytes()==(logs/'cert.raw').read_bytes()
 s=subprocess.check_output([sys.executable,'-B','norm_inputs.py',out],cwd=root)
 assert s==(logs/'norm-config.log').read_bytes()
 assert len(list(p.glob('n[0-9]*')))==50
 for line in (logs/'norm-config.log').read_text().splitlines():
  j,h,r,k,_,d,w=map(int,line.split())
  row=(p/('n%d'%h)).read_text().splitlines()
  assert list(map(int,row[0].split()))==[j,d,0,r,k,w]
  assert int(row[-1].split()[0])==4
print('Saved reports and DFS inputs verified')
