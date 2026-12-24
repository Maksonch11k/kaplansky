'use strict'
const assert=require('node:assert/strict')
const t=require('../engine/turbo.cjs'),d=require('../engine/dense67.cjs')
const f=require('../engine/frontier72.cjs'),{points,measure}=require('./cores.cjs')
const {native}=require('../engine/backend.cjs')
assert.equal(native?.lazy72,1)
assert.equal(t.inventory(10,10).chosen,'425')
for(const [n,m] of [[3,40],[4,16],[5,18],[6,10],[7,10],[8,10],[9,16],[10,12],[11,12],[12,12],[13,24],[32,32],[33,36],[40,40],[1000,1000]]){
  const inv=t.inventory(n,m)
  assert(inv.frontier72)
  const roots=[]
  t.enumerateRange(n,m,0,1000,r=>roots.push(r))
  assert.equal(roots.length,n-1-Math.ceil(n/(m-1)))
  for(const root of [roots[0],roots[roots.length-1]]){
    const limit=n>32?100:n>15?280:1800
    const run=(cursor,budget,opts={})=>t.slice(n,m,root,cursor,budget,{parallel:true,...opts})
    const a=run(null,limit)
    assert(a.tests&&a.preview.length<=64)
    let cursor=null,k=0,open=0
    do{
      const b=run(cursor,Math.min(limit-k,73),{resident:k%3!==0})
      k+=b.tests;open+=b.open;cursor=b.cursor
      if(b.done)break
      assert(b.pos>=0&&b.pos<=1)
      assert(cursor.v===72)
    }while(k<limit)
    assert.equal(k,a.tests)
    assert.equal(open,a.open)
    assert.deepEqual(cursor,a.cursor)
    if(!a.done){
      const built=run(null,limit,{until:a.cursor})
      assert(built.done)
      assert.equal(built.tests,limit)
      assert.throws(()=>run({...cursor,hash:'invalid'},1))
      for(const cut of a.cuts){
        const z=run(cut.cursor,1,{until:cut.cursor})
        assert(z.done&&!z.tests)
      }
      const c=run(null,13)
      const split=c.cuts.find(z=>z.pos<a.pos)
      if(split){
        const left=run(c.cursor,limit,{until:split.cursor})
        const right=run(split.cursor,limit,{until:a.cursor})
        assert(left.done&&right.done)
        assert.equal(c.tests+left.tests+right.tests,limit)
        assert.equal(c.open+left.open+right.open,a.open)
      }
    }
  }
  console.log(n+'x'+m,'replayed',roots.length,'starts available')
}
for(const point of points){
  const {root,start}=point
  const p=d.rewind67(root,start)
  assert(p.path.length<=start.path.length)
  assert.throws(()=>t.slice(10,10,root,start,1))
  const a=t.slice(10,10,root,p,4096,{parallel:true})
  const b=t.slice(10,10,root,p,113,{parallel:true})
  if(!a.done&&!b.done){
    const c=t.slice(10,10,root,b.cursor,30000,{parallel:true,until:a.cursor})
    assert(c.done&&b.open+c.open===a.open)
    for(const cut of b.cuts)assert(t.slice(10,10,root,cut.cursor,1,{until:cut.cursor}).done)
  }
  const sample=measure(point,60000,{})
  assert(sample.done)
  if([26,27].includes(root.dense67+1))assert.equal(sample.byCosets72,1)
}
const g=f.slice(10,10,{frontier72:1,h:7},null,800,{parallel:true})
assert(g.tests&&g.stats.pairTests>0)
const seed=points[0].E
assert.deepEqual(d.fixed(seed,null,128),d.fixed(seed,null,128,{greedy:true,deferred:true}))
console.log('Turbo 7.2 tests passed')

