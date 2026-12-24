"""Pack dense cell pairs emitted by extract_v4. No identity by hash."""
import json
from pathlib import Path
import struct
import sys
buf=bytearray(b'KNG1'+bytes(4))
count=portable=0
for line in sys.stdin:
    if line.strip() in ('[',']'): continue
    a=json.loads(line.strip().rstrip(','))
    n=len(a)//4
    assert 2<=n<=18 and len(a)==4*n+1
    assert all(0<=i<=15 for i in a[1:])
    assert a[0]==0 or a[0]==1+max(max(a[3::4]),max(a[4::4]))
    buf.append(n+(64 if a[0] else 0))
    for k in range(1,len(a),4):
        for j in (0,1):
            buf.append(16*a[k+j+2]+a[k+j])
    count+=1
    portable+=not a[0]
struct.pack_into('<I',buf,4,count)
buf.extend(bytes((-len(buf))%4))
Path(sys.argv[1]).write_bytes(buf)
print(count,portable,len(buf))
