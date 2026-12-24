'use strict'
const assert=require('node:assert/strict')
const points=require('./fringe.json'),{next}=require('../lab72/cores.cjs')
const dense=require('../engine/dense67.cjs')
const {native}=require('../engine/backend.cjs')
const {waiting}=require('../parts.cjs')
const t=require('../engine/turbo.cjs')
assert.equal(typeof native?.blocks73,'function')
const run={lazy72:true,tasks:points.map(({root,here},i)=>({
 index:root.dense67,parts:[{key:0,round:400-i,cursor:here}]}))}
const lanes=waiting(run,[]).slice(0,6)
assert.deepEqual(lanes.map(x=>1+x.task.index),[16,18,20,21,22,26])
for(let i=0;i<100;i++){
 const w=lanes[i%6]
 w.piece.round++
 assert.equal(waiting(run,lanes.filter(l=>l!==w).map(l=>({task:l.piece})))[0].task,w.task)
}
for(const [id,kind] of [[20,'byEquations73'],[21,'byForest73'],[22,'byForest73'],[26,'byBlocks73']]){
 const {root,here,start}=points.find(p=>p.root.dense67===id-1)
 const slice=(here,limit,extra)=>dense.slice(root,here,limit,{parallel:true,deferred:true,blocks73:2,...extra})
 const until=next(root,start)
 const empty=slice(here,1,{until:here})
 assert(empty.done&&!empty.tests&&!empty.stats.checks73)
 const short=slice(here,10,{blocks73:0})
 assert(!short.done)
 assert.deepEqual(short.cursor.path.slice(0,start.path.length),start.path)
 for(const end of [short.cursor,until]){
   const solved=slice(here,1,{until:end})
   assert(solved.done&&!solved.open)
   assert.equal(solved.stats[kind],1)
   if(id===26)assert(solved.stats.cuts73>0&&solved.stats.partitions73===1)
 }
 const suffix=slice(here,1)
 assert.deepEqual(suffix.cursor,until)
 assert(!suffix.open&&!suffix.done)
 assert.deepEqual(slice(until,20).cursor,slice(here,21).cursor)
 console.log('verified pruning at both interval boundaries',id,kind)
}
const out=new Int32Array(8)
assert.equal(native.blocks73(10,10,new Int32Array(4),100,5,0,out),-1)
assert.equal(native.blocks73(10,10,Int32Array.of(0,8,2,1),1,5,0,out),0)
for(const [n,m] of [[3,40],[6,10],[7,10],[12,14],[31,32],[44,46],[1000,1000]]){
 let root
 t.enumerateRange(n,m,0,1,r=>root=r)
 const limit=n>=32?300:1100
 const a=t.slice(n,m,root,null,limit,{parallel:true,blocks73:1})
 if(n===3)assert(!a.done&&a.tests===limit&&a.stats.maxDepth>3)
 if(a.cursor){
   const b=t.slice(n,m,root,a.cursor,limit,{blocks73:1,until:a.cursor})
   assert(b.done&&!b.open&&!b.tests)
 }
 console.log(n+'x'+m,'upper bounds and resume OK')
}


// A possible partial covering can still rule out a specific join. The
// standalone group checker must independently reject the same two edges.
{
 const {root,start}=points.find(p=>p.root.dense67===38)
 const e=Int32Array.from(dense.slice(root,start,1,{deferred:true}).preview.flat())
 assert.equal(e.length,80)
 const buf=new Int32Array(4096),a=Int32Array.of(...e,1,5,4,8,3,5,9,4)
 const permuted=Int32Array.of(...e.slice(4),...e.slice(0,4),...a.slice(80))
 assert.equal(native.probe(10,6,a,22,buf),3)
 assert.equal(native.certificate(buf),4)
 for(const m of [10,12,14]){
   const check=(v,d)=>native.prefix72(10,m,v,d,5,9)
   assert.equal(check(a,22),0)
   assert.equal(native.blocks73(10,m,e,20,5,2,out),0)
   assert.equal(out[7],1)
   assert.equal(check(a,21),0)
   assert.equal(check(a,22),5)
   assert.equal(check(permuted,22),0)
   assert.equal(check(a,22),5)
   console.log('Conditional conflict reused and restricted to its prefix',10,m)
 }
}
