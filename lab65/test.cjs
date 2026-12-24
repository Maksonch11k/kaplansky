'use strict'
// No server, working files or knowledge database are needed.
const assert=require('node:assert/strict')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const root=path.dirname(__dirname)
const cases=require('./data/stars.json')
const mode=process.argv[2]||''
if(!mode){
  for(const [name,mining,closures,gaps] of [['on','2','1','0'],['off','0','0','0'],['gap','0','0','1'],['invalid','999999999999999999999','','0']]){
    execFileSync(process.execPath,[__filename,name],{env:{...process.env,KAP_JOINT:'1',KAP_MINING65:mining,KAP_CLOSURES65:closures,KAP_GAPS65:gaps,KAP_PROJECT65:'0',KAP_REQUIRE_NATIVE:'1',KAP_JOINT_MS:'30000'},stdio:'inherit'})
  }
  console.log('Turbo 6.5 Lab passed')
}else{
 const {native}=require(root+'/engine/backend.cjs'),{slice}=require(root+'/engine/turbo.cjs')
 const stat=()=>{const q=new Int32Array(32);const m=native.mining65(q);assert.equal(m,mode==='on'?2:0);return [...q]}
 const reset=()=>{assert.equal(native.reset(),0);assert(stat().every(v=>v===0))}
 const full=(t,hooks={})=>{
   const {n,m,E}=t
   const r=slice(n,m,E,null,16384,{local:true,joint:true,...hooks})
   assert(r.done&&!r.cursor&&!r.samples.length&&!r.open&&r.stats.byJoint===1&&r.tests===1)
   return r.stats
 }
 reset()
 assert.equal(native.mining65(new Int32Array(31)),-1)
 if(mode==='gap'){
   const t=cases.find(t=>t.n===6&&t.i===1823)
   const z=full(t);assert.equal(z.jointNodes,91982);assert.equal(stat()[19],151)
 }else if(mode==='on'){
   let a=full(cases[1]);assert.equal(a.jointNodes,9524);assert.equal(stat()[15],1457)
   let b=full(cases[2]);assert.equal(b.jointNodes,29049);assert.equal(stat()[4],247);assert.equal(stat()[5],247)
   reset()
   assert.equal(full(cases[1],{learning:false}).jointNodes,15363)
   assert(stat().every(v=>v===0))
   const {n,m,E}=cases[2]
   const ref=slice(n,m,E,null,16,{local:true})
   reset();let polls=0
   const stopped=slice(n,m,E,null,16,{local:true,joint:true,jointContinue:()=>++polls<4})
   assert(stopped.stats.jointStopped===1&&!stopped.done&&stopped.cursor)
   assert.deepEqual(stopped.cursor,ref.cursor)
   const never=()=>assert.fail('entered a joint proof inside a cursor interval')
   const part=slice(n,m,E,null,32,{local:true,joint:true,until:stopped.cursor,jointContinue:never})
   assert(part.done&&!part.open&&!part.cursor)
   const before=stat()
   slice(n,m,E,stopped.cursor,16,{local:true,joint:true,jointContinue:never})
   assert.deepEqual(stat(),before)
   async function worker(){
      const signal=new Int32Array(new SharedArrayBuffer(4))
      const q=new Worker(root+'/worker.cjs',{workerData:{role:'search',n,m,ms:240,signal,origin:'7×10',maxMemo:1024,learning:true}})
      const work=async t=>{
        const msg=once(q,'message')
        q.postMessage({tasks:[{index:t.i,edges:t.E,key:0,cursor:null,until:null}],delta:[]})
        const [packet]=await msg
        return packet.batch[0]
      }
      try{
        Atomics.store(signal,0,2);const stop=await work(cases[2])
        assert(stop.cursor&&stop.stats.jointStopped===1&&!stop.stats.byJoint)
        Atomics.store(signal,0,0)
        let count=0
        for(const t of [cases[2],cases[6]]){
          const res=await work(t)
          assert(res.done&&!res.open&&res.stats.byJoint&&res.stats.proposed65>0&&res.stats.synthHits65>0)
          count+=res.stats.otherStar65||0
        }
        assert(count>0)
      }finally{await q.terminate()}
   }
   worker().then(()=>console.log('worker pause, restart and proof counters passed')).catch(e=>{console.error(e);process.exitCode=1})
 }else{
    assert.equal(full(cases[1]).jointNodes,15363)
    assert.equal(stat()[3]+stat()[14],0)
 }
 console.log('mode '+mode+' passed')
}
