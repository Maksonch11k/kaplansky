'use strict'
// This laboratory exercises the pre-7.1 traversal explicitly.
process.env.KAP_TREE7='0'
const assert=require('node:assert/strict')
const {native}=require('../engine/backend.cjs')
const t=require('../engine/turbo.cjs')
const {rows}=require('./inputs.cjs')
const {run}=require('./label.cjs')
assert(t.denseEnabled&&native?.dense67)
const starts=[]
t.generate(10,10,e=>{starts.push(e)})
assert.equal(starts.length,425)
assert.equal(t.inventory(10,10).cores,76311)
assert.equal(new Set(starts.map(e=>e.key.split('-')[0])).size,67)
assert.equal(new Set(starts.map(e=>e.key)).size,425)
assert.equal(t.inventory(6,10).chosen,'2076')
const legacy=require('node:child_process').execFileSync(process.execPath,['-e',
  "const t=require('./engine/turbo.cjs');console.log(t.denseEnabled,t.inventory(10,10).chosen)"],{
  cwd:require('node:path').resolve(__dirname,'..'),windowsHide:true,encoding:'utf8',
  env:{...process.env,KAP_DENSE67:'0'}})
assert.equal(legacy.trim(),'false 83239393')
for(const {key} of starts){
  const [t,len]=key.split('-')
  assert.equal(len.length,10-Number(t[0]))
  assert.equal([...len].map(Number).reduce((a,b)=>a+b),10)
}
const other=[]
t.enumerateRange(10,10,'1',2n,e=>{other.push(e)})
assert.deepEqual(other,starts.slice(1,3))
assert.throws(()=>t.slice(10,10,{...starts[0],key:'bad'},null,1))
function safe(p){
  const cells=new Set()
  for(const [a,b,i,j] of p){
    assert.notEqual(a,b);assert.notEqual(i,j)
    for(const x of [10*a+i,10*b+j]){
      assert(!cells.has(x)&&x>=0&&x<100);cells.add(x)
    }
  }
}
function check(k,budget){
  const e=starts[k]
  const x=t.slice(10,10,e,null,budget,{parallel:true})
  assert(!x.done&&x.cuts.length>0&&x.tests===budget)
  assert(x.preview.length>0);safe(x.preview)
  assert.equal(x.cursor.v,67)
  const bad={...x.cursor,path:[0]}
  assert.throws(()=>t.slice(10,10,e,bad,2))
  assert.throws(()=>t.slice(10,10,starts[k+1],x.cursor,2))
  assert(t.slice(10,10,e,x.cursor,2,{until:x.cursor}).done)
  let a=null,total=0
  while(total<budget){
    const y=t.slice(10,10,e,a,Math.min(89,budget-total),{parallel:true})
    assert(!y.done&&y.tests>0)
    a=y.cursor;total+=y.tests
  }
  assert.deepEqual(a,x.cursor)
  // Re-run a prefix as exact disjoint intervals, including a split
  // point returned while traversing the suffix. All nodes count once.
  const goal=t.slice(10,10,e,x.cursor,1500,{parallel:true})
  assert(!goal.done)
  const span={until:goal.cursor,parallel:true}
  const head=t.slice(10,10,e,x.cursor,8,span)
  assert(!head.done && head.cuts.length)
  let z=head.cursor,n=head.tests
  for(const c of [...head.cuts.map(v=>v.cursor),goal.cursor]){
    const part=t.slice(10,10,e,z,1501,{until:c})
    assert(part.done&&!part.cursor)
    n+=part.tests;z=c
  }
  assert.equal(n,1500)
  return x
}
check(0,512)
const y=check(318,4096)
assert(y.stats.denseFive&&y.stats.denseTail&&y.stats.denseFour)
const one=t.slice(10,10,starts[0],null,50000)
assert(one.done&&!one.open)
const right=t.slice(10,10,starts[0],null,50000,{continue:()=>false})
assert(!right.done&&right.tests===1)
assert.equal(right.tests+t.slice(10,10,starts[0],right.cursor,50000).tests,one.tests)
const seed=require('./prefixes.json').find(r=>r.origin==='6.6').E
const fixed=(c,b)=>t.slice(10,10,seed,c,b,{fixed:true,local:true})
const first=fixed(null,1)
assert(!first.done)
{
  const next=fixed(first.cursor,255),whole=fixed(null,256)
  assert.equal(whole.tests,first.tests+next.tests)
  assert.deepEqual(whole.cursor,next.cursor)
  assert.throws(()=>t.slice(10,10,seed.slice(0,-1),first.cursor,8,{fixed:true}))
}
const ex=run(rows[36])
assert.equal(ex.status,'closed');assert.equal(ex.tests,487)
const clash=run(rows.find(r=>r.code==='4422200002'))
assert.equal(clash.live,92)
assert.equal(clash.digest,'12926972742884504332')
assert.throws(()=>t.slice(10,10,[[0,1,1,1]],null,256,{fixed:true}))
assert.throws(()=>t.slice(10,10,[[0,1,1,2],[0,2,1,3]],null,256,{fixed:true}))
assert(t.slice(10,10,[[0,1,0,1],[0,1,1,0]],null,32,{fixed:true}).done)
assert.equal(native.dense67(new Int32Array(2),Int32Array.of(0),new Int32Array(512),()=>0),-1)
console.log('10x10 dense catalogue, label checks, native resume, split, tail and negative tests OK')
