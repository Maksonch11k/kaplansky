"""Two paired orders. Ranges are observations, not confidence intervals."""
import contextlib,io,pathlib
with contextlib.redirect_stdout(io.StringIO()) as checks:
 import audit30 as chk
 revA=chk.load('A','vA30','rev30')
 revB=chk.load('joint','joint30','rev30')
assert pathlib.Path('rev30.validation').read_bytes()==pathlib.Path('stars30.validation').read_bytes()
forwardA=(chk.a,chk.x,chk.m)
forwardB=(chk.b,chk.y,chk.n)
allruns=[forwardA,forwardB,revA,revB]
assert len({x[0]['folder'] for x in allruns})==4
assert len({x[0]['suite'] for x in allruns})==1
def counters(batch):
 t,groups,mapping=batch
 return [(g['id'],g.get('mining'),[(x['j'],x['i'],x['calls'],x['tests'],x['byJoint'],x['jointNodes'],x['jointProbes'],x['jointStopped']) for x in g['rows']]) for g in groups]
assert counters(forwardA)==counters(revA)
assert counters(forwardB)==counters(revB)
assert all(chk.m[j][1]['byJoint']==chk.n[j][1]['byJoint'] for j in chk.m)
print('A = 6.4, B = prototype. AB then BA. Verified 4 x 256 completed (1024 attempts); per-star counters identical on repeat.')
print('Metric (s)             A1       B1       A2       B2    A_sum    B_sum    ratio    AB     BA  half spread A/B (%)')
def show(k,values):
 a,b,c,d=values
 ratio=(a+c)/(b+d)
 rel=lambda x,y:abs(x-y)/(x+y)*100
 print('%-19s %8.3f %8.3f %8.3f %8.3f %8.3f %8.3f %7.4f %6.4f %6.4f %4.1f/%4.1f'%(k,a,b,c,d,a+c,b+d,ratio,a/b,c/d,rel(a,c),rel(b,d)))
for key in ('elapsed','cpu','opened','close'):
 show('total '+key,[r[key]/1000 for r,_,_ in allruns])
for key in ('wall','cpu','startup','save','work','workCPU'):
 show('batches '+key,[sum(x[key] for x in gs)/1000 for _,gs,_ in allruns])
for size in ('6x12','7x10','8x8'):
 show(size+' wall',[sum(x['wall'] for x in gs if x['id'].endswith(size))/1000 for _,gs,_ in allruns])
for j in (240,247):
 show('j='+str(j),[m[j][1]['wall']/1000 for _,_,m in allruns])
print('Peak MiB A1 B1 A2 B2',*(round(r['peakKiB']/1024,1) for r,_,_ in allruns))
print('All-in speed ratio A/B (min..max):',end=' ')
a,b,c,d=[r['elapsed'] for r,_,_ in allruns]
print(round(min(a/b,c/d),4),round(max(a/b,c/d),4))
print('Half spread relative to mean (%) = 100*abs(t1-t2)/(t1+t2). It includes background load, placement, I/O and timing fluctuations.')
