'use strict'
// Replay real queue messages one star at a time with the normal time guard.
// This checks end-to-end decisions. It is not a timing reference for slice.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {Worker}=require('node:worker_threads'),{once}=require('node:events')
const root=path.resolve(__dirname,'../../..')
const {enumerateRange}=require(root+'/engine/turbo.cjs')
async function run(){
 const more=process.argv.includes('--extended')
 const groups=new Map(),seen=new Set()
 for(const name of ['all','blind','selected','extra','short','5x14','8x8','square2','remaining',...(more?['square3','square4']:[])]){
  const f=path.join(['all','blind'].includes(name)?root+'/joint64/tests':__dirname,name+'.in')
  for(const line of fs.readFileSync(f,'utf8').trim().split(/\r?\n/)){
   const [n,m,i,d,...cells]=line.split(' ').map(Number)
   let edges
   enumerateRange(n,m,i,1,q=>edges=q)
   assert(d===n&&edges.length===d)
   assert.deepEqual(edges.flat(),cells)
   assert(!seen.has([n,m,i].join('/')))
   seen.add([n,m,i].join('/'))
   if(!groups.has(n))groups.set(n,[])
   groups.get(n).push({name,n,m,i,edges})
  }
 }
 assert.equal(seen.size,more?350:190)
 for(const stars of groups.values()){
  const {n,m}=stars[0],signal=new Int32Array(new SharedArrayBuffer(4))
  const w=new Worker(root+'/worker.cjs',{workerData:{role:'search',n,m,signal,ms:240,origin:n+'×'+m,maxMemo:100000,learning:true},env:{...process.env,KAP_JOINT:'1'}})
  try{
   for(const s of stars){
    assert(s.n===n&&s.m===m)
    let calls=0,total=0,joint=0,stopped=0,cursor=null,start=performance.now()
    do{
     const ready=once(w,'message')
     w.postMessage({tasks:[{index:s.i,key:0,edges:s.edges,cursor,until:null}],delta:[]})
     const [{batch}]=await ready
     assert.equal(batch.length,1)
     const out=batch[0]
     assert(!out.open&&out.done===!out.cursor&&out.tests>0)
     if(out.stats.byJoint){
       assert(!cursor&&out.done&&out.maxFull===m&&!out.wide)
     }
     total+=out.tests;cursor=out.cursor;calls++
     joint+=out.stats.byJoint||0;stopped+=out.stats.jointStopped||0
     assert(calls<1000)
    }while(cursor)
    console.log(JSON.stringify({n,m,i:s.i,done:true,total,calls,joint,stopped,wallMs:performance.now()-start}))
   }
  }finally{await w.terminate()}
 }
}
run().catch(e=>{console.error(e);process.exitCode=1})
