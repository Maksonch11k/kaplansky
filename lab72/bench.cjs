'use strict'
// Use matching boundaries in the common first-five prefix, not an
// equal time sample from two unrelated trees.
const assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const {performance:clock}=require('node:perf_hooks')
const {points,measure,next}=require('./cores.cjs')
const dense=require('../engine/dense67.cjs')
const t=require('../engine/turbo.cjs')
const h=require('../engine/hierarchy7.cjs')
const limit=60000
const digest='055f73399dda13a2e45044a1868e17a00eac83e2a50f853c3d233fcc7a0a34ee'
function previous(p){
 const {root,start}=p,path=dense.rewind67(root,start).path
 const seed=[]
 let offset=0
 for(const x of root.key.split('-')[1]){
   for(let j=1;j<Number(x);j++)seed.push([0,1,offset+j-1,offset+j])
   offset+=Number(x)
 }
 const hash=createHash('sha256').update(JSON.stringify(['dense67',digest,0,root.key,seed,path])).digest('hex')
 const cursor={v:67,path,hash},until=next(root,cursor)
 const before=clock.now()
 // KAP_TREE7=0 compatibility path, 6.7 traversal before new propagation.
 const a=dense.slice(root,cursor,limit,{propagate:false,until})
 return {tests:a.tests,done:a.done,open:a.open,ms:+(clock.now()-before).toFixed(2)}
}
const intervals=[]
for(const p of points){
 const baseline=previous(p),q=measure(p,limit,{})
 assert.equal(baseline.open,0)
 const current={tests:q.tests,done:q.done,open:q.open,ms:q.ms}
 intervals.push({id:q.id,key:q.name,baseline,current})
}
function sample(mod,n,m,budget){
 let root
 mod.enumerate(n,m,0,1,e=>root=e)
 const start=clock.now(),a=mod.slice(n,m,root,null,budget,{parallel:true})
 return {ms:+(clock.now()-start).toFixed(2),steps:a.tests,depth:a.stats.maxDepth,probes:a.stats.pairTests,done:a.done}
}
const sizes=[]
const f=require('../engine/frontier72.cjs')
for(const [n,m] of [[3,40],[6,10],[9,16],[10,10],[10,12],[12,12],[17,22],[40,40],[1000,1000]]){
 const steps=n>32?512:4096
 sizes.push({n,m,oldMatrix:sample(h,n,m,steps),online:sample(f,n,m,steps)})
}
console.log(JSON.stringify({version:require('../package.json').version,backend:t.backend,node:process.version,
  platform:process.platform,limit,intervals,sizes},null,2))

