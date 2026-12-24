"""Run from graph/all5. Depends on nauty-geng and nauty-labelg in PATH."""
from pathlib import Path
import subprocess as sp
from collections import Counter
import hashlib
def encode(a):
    assert len(a)==12 and all(0<=m<4096 and m.bit_count()==5 for m in a)
    def edge(i,j):
        return a[i]>>(11-j)&1
    assert all(not edge(i,i)for i in range(12))
    assert all(edge(i,j)==edge(j,i)for i in range(12)for j in range(i))
    b=[edge(i,j)for j in range(12)for i in range(j)]
    return bytes([75]+[63+sum(b[i+t]<<(5-t)for t in range(6))for i in range(0,66,6)])+b'\n'
def canon(raw):
    return sp.check_output(['nauty-labelg'],input=raw).splitlines()
a=canon(b''.join(encode(list(map(int,l.split('|')[0].split())))for l in Path('regular.txt').open()))
b=canon(sp.check_output(['nauty-geng','-d5','-D5','12']))
assert len(a)==len(set(a))==len(b)==7849
assert Counter(a)==Counter(b)
print('Canonical graph6 SHA256, sorted lines with LF:',hashlib.sha256(b''.join(x+b'\n'for x in sorted(a))).hexdigest())

