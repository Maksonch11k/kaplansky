from pathlib import Path
from collections import Counter
import sys
base=Path(sys.argv[1])if len(sys.argv)>1 else Path('logs')
raw=(base/'double.raw').read_text().splitlines()
stable={int(l.split()[0]):l for l in (base/'reroot.raw').read_text().splitlines()}
elim={int(l.split()[0])for l in (base/'commute-covers.log').read_text().splitlines()}
count=Counter();needed={}
for h,l in stable.items():
 j,r,k,n,out,*z=map(int,l.split())
 if k not in (4,5):continue
 if h in elim:
  count[k,'commute']+=1
  continue
 if h in {184,648,701,735}:
  l=str(h)+' '+raw[h].split(' ',1)[1]
 count[k,'check']+=1
 needed[h]=l
print(count)
(base/'cert.raw').write_text(''.join(l+'\n'for l in needed.values()))
