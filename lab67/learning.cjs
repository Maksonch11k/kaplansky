'use strict'
// This laboratory exercises the pre-7.1 traversal explicitly.
process.env.KAP_TREE7='0'
const assert=require('node:assert/strict')
const t=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const {rule}=require('../transfer/verify.cjs')
const {minimizePairs}=require('../transfer/reduce.cjs')
assert.equal(native.denseTraining67,1)
const roots=[]
t.generate(10,10,x=>{roots.push(x)})
const collision=[0,0,1,0,1,0,1,1,0]
const scoped=[3,0,1,0,1,0,1,1,2]
const install=p=>native.rule(Int32Array.from(p),1)
const fixed=(seed,hooks={})=>t.slice(10,10,seed,null,1,{fixed:true,learning:true,...hooks})
native.reset()
assert.equal(install(scoped),1)
assert.equal(install([0,...scoped.slice(1)]),0)
assert.equal(fixed([[6,7,5,4],[6,7,4,9]]).stats.byRule,0)
assert.equal(install(collision),1)
const prefix=[]
for(let c=2;c<10;c+=2)for(let p=0;p<10;p++)prefix.push([c,c+1,p,(p+3)%10])
prefix.push([0,1,4,8],[1,0,4,8])
// The two matching host edges have ordinals 40 and 41. The last edge
// has flipped endpoints. Its labels are unrelated to the imported rule.
const used=[]
const deep=fixed(prefix,{onUse:(p,free)=>used.push([p,free])})
assert.equal(deep.stats.byRule,1)
assert.equal(deep.stats.denseRecent,1)
assert.deepEqual(used,[[collision,16]])
assert.equal(fixed(prefix,{learning:false}).stats.byRule,undefined)
native.reset()
assert.equal(native.refine(Int32Array.of(1),6,new Int32Array()),1)
const pending=[]
const lesson={learning:true,onConflict:r=>pending.push(r)}
const busy=t.slice(10,10,roots[318],null,4096,{...lesson,backlog:true})
assert.equal(busy.stats.denseQueued,0)
assert.equal(pending.length,0)
const x=t.slice(10,10,roots[318],null,4096,lesson)
assert(x.stats.denseLong>0&&x.stats.denseQueued===pending.length&&pending.length>0)
const proofs=[]
for(const p of pending){
  assert(p[0]===10&&p.length<=73)
  const q=minimizePairs(p)
  if(q){assert(rule(q));proofs.push(q)}
}
assert(proofs.length>0)
native.reset()
for(const p of proofs)assert.equal(install(p),1)
const newProofs=[],reused=[]
let checked=0,hits=0,learned=0
for(const i of [0,5,11,101,318,419]){
  const root=roots[i]
  const until=t.slice(10,10,root,null,4096,{learning:false}).cursor
  assert(until)
  let a=null,total=0
  do{
    const y=t.slice(10,10,root,a,257,{learning:true,parallel:true,until,
      onUse(p){reused.push(p)},
      onRule(p){newProofs.push(p)}})
    for(const p of newProofs.splice(0)){assert(rule(p));learned++}
    for(const p of reused.splice(0))assert(rule(p))
    total+=y.tests;hits+=y.stats.byRule
    assert(total<=4096&&!y.open)
    a=y.cursor
    if(!a)assert(y.done)
  }while(a)
  checked+=total
}
assert(hits>0&&learned>0)
console.log({checked,hits,learned,proposals:pending.length,confirmed:proofs.length})
native.reset()
