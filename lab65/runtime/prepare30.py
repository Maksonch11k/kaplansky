"""Create extra lab copies without changing the controls."""
import hashlib,shutil
from pathlib import Path
for label in ['vA','joint']:
 src,dst=Path(label),Path(label+'30')
 if not dst.exists():
  shutil.copytree(src,dst)
  old=(src/'worker.cjs').read_bytes()
  assert old.count(b'start+10000')==1
  (dst/'worker.cjs').write_bytes(old.replace(b'start+10000',b'start+30000'))
 assert (src/'worker.cjs').read_bytes().replace(b'start+10000',b'start+30000')==(dst/'worker.cjs').read_bytes()
 assert (src/'native/kap.node').read_bytes()==(dst/'native/kap.node').read_bytes()
 print(label,hashlib.sha256((src/'native/kap.node').read_bytes()).hexdigest())
