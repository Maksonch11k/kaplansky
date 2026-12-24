'use strict'
// A proof of one complete physical star cannot be credited to a v4 cut.
const assert=require('node:assert/strict')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const path=require('node:path')
const {enumerateRange,slice}=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
function setup(n,m,i){
  let E
  enumerateRange(n,m,i,1,q=>E=q)
  assert(E&&E.length===n)
  return E
}
for(const [n,m,i,nodes,probes] of [[6,12,1269,42332,1143],[7,10,9589,20440,7819],[8,8,48002,17411,50895],[5,14,22,168593,12865],[5,14,7,178253,4539]]){
  const E=setup(n,m,i)
  const run=(cursor,opts)=>slice(n,m,E,cursor,16,{local:true,...opts})
  native.reset()
  const ref=run(null,{})
  assert(!ref.done&&ref.cursor)
  native.reset()
  let polls=0
  const stop=run(null,{joint:true,jointContinue:()=>++polls<4})
  assert.equal(polls,4)
  assert.equal(stop.stats.jointStopped,1)
  assert(stop.stats.jointNodes>0&&!stop.stats.byJoint)
  assert.equal(stop.tests,ref.tests)
  assert.deepEqual(stop.cursor,ref.cursor)
  assert.equal(stop.open,ref.open)
  const never=()=>{throw Error('Entered joint64 inside a partial traversal')}
  const bound=run(null,{joint:true,until:stop.cursor,jointContinue:never})
  assert(bound.done&&bound.open===0&&!bound.stats.byJoint)
  const part=run(stop.cursor,{joint:true,jointContinue:never})
  assert(part.tests>0&&!part.stats.byJoint)
  const empty=run(stop.cursor,{joint:true,until:stop.cursor,jointContinue:never})
  assert(empty.done&&empty.tests===0)
  const summary={}
  const proof=run(null,{joint:true,summary})
  assert(proof.done&&proof.tests===1&&!proof.open&&!proof.cursor&&!proof.samples.length)
  assert.equal(proof.stats.byJoint,1)
  assert.equal(proof.stats.jointNodes,nodes)
  assert.equal(proof.stats.jointProbes,probes)
  assert.deepEqual(summary,{maxFull:m,wide:false})
}
// These roots already carry an equation. Keep the ordinary dispatcher.
for(const [n,m,i] of [[5,14,19],[6,12,270],[6,12,377]]){
  const E=setup(n,m,i)
  native.reset()
  const z=slice(n,m,E,null,16384,{local:true,joint:true,jointContinue:()=>assert.fail('Inherited relation')})
  assert(z.done&&!z.cursor&&!z.open&&!z.stats.byJoint)
}
async function workerCheck(){
  const n=7,m=10,i=9589,edges=setup(n,m,i)
  const signal=new Int32Array(new SharedArrayBuffer(4))
  const w=new Worker(path.join(__dirname,'..','worker.cjs'),{workerData:{
    role:'search',n,m,signal,ms:240,origin:'7×10',maxMemo:1024,learning:false
  },env:{...process.env,KAP_JOINT:'1'}})
  const run=async(splitSoon=false)=>{
    const ready=once(w,'message')
    w.postMessage({tasks:[{index:i,key:0,edges,cursor:null,until:null}],delta:[],splitSoon})
    const [{batch}]=await ready
    assert.equal(batch.length,1)
    return batch[0]
  }
  try{
    Atomics.store(signal,0,2)
    const cut=await run()
    assert(!cut.done&&cut.cursor&&!cut.open&&cut.stats.jointStopped===1)
    Atomics.store(signal,0,0)
    const ready=await run()
    assert(ready.done&&!ready.cursor&&!ready.open&&ready.stats.byJoint===1)
    assert.equal(ready.maxFull,m); assert(!ready.wide)
  }finally{await w.terminate()}
}
workerCheck().then(()=>console.log('Full stars, cooperative stop, worker accounting and v4 replay OK'))

