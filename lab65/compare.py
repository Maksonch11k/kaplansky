import sys,json,collections as C,statistics as st
def report(file,other=None):
 v=C.defaultdict(list)
 for l in open(file):
  t=json.loads(l)
  if not t.get('init'):v[t['v']].append(t)
 if other:v={0:report(other)[0],1:v[0]}
 return v
def log(v):
 if len(v)<2:return
 a,b=v[0],v[1];q=min(len(a),len(b))
 a,b=a[:q],b[:q]
 assert all(r['digest']==s['digest'] for r,s in zip(a,b))
 prev=[0]*32
 for i in b:
  cur=i.get('learn',prev);i['inc']=[x-y for x,y in zip(cur,prev)];prev=cur
 for k in [None,5,6,7,8]+(['seg'+str(i) for i in range(4)] if q>=64 else []):
  x=[(r,s) for i,(r,s) in enumerate(zip(a,b))if not k or r['n']==k or k=='seg'+str(i*4//q)]
  if not x:continue
  s=lambda f: [sum(z[j].get(f,0)for z in x)for j in range(2)]
  u,w=s('cpu');p,r=s('jointNodes')
  print(k,len(x),'%.3f→%.3f %.3fx'%(u/1000,w/1000,u/w), 'nodes',p,r,'%.1f%%'%(100*r/max(1,p)), 'hits', [sum(y['inc'][i] for _,y in x)for i in [2,3,4,5,6,7,8,12]])
 print('counts:',prev[:20])
if __name__=='__main__':
 for f in sys.argv[1:]:
  print(f)
  v=report(f)
  print(len(v[0]),sum(x['cpu']for x in v[0]),sum(x.get('jointProbes',0)for x in v[0]))
  log(v)

