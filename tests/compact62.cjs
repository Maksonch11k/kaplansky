'use strict'
// Two actual search-style readers, one writer, stale snapshots, recycled
// slots, collisions and independent observations of backing store usage.
const assert=require('node:assert/strict')
const {Worker,workerData,parentPort}=require('node:worker_threads')
const {once}=require('node:events')
const {setTimeout:delay}=require('node:timers/promises')
const {Ram,View,hashWord,checked}=require('../transfer/ram.cjs')
const key=i=>'record-'+i+'-'+('AB'.repeat(22))
const tag=i=>hashWord('k'+(i>>1))&0x7fffffff
const anchor=i=>i%11===0&&i%7!==0?'x-'+i:null
const digest=i=>i.toString(16).padStart(64,'0')
function lookup(view,i){
  const k=key(i),kind=+(i%7===0)
  const list=view.find(tag(i),kind,5,k)
  if(list===null)return false
  assert.equal(list.length,1,'missing '+i)
  const row=list[0]
  assert.equal(row.key,k);assert.equal(row.digest,digest(i))
  assert.equal(row.origin,'5×12')
  assert(checked(row,()=>true))
  if(kind){
    const other=view.find(tag(i),kind,6,k)
    if(other===null)return false
    assert.deepEqual(other,[])
  }
  if(anchor(i)){
    const matches=view.find(hashWord(anchor(i)),2,0,k)
    if(matches===null)return false
    assert.equal(matches[0].key,k)
  }
  return true
}
if(workerData?.testing){
  const view=new View(workerData.state)
  workerData.state=null
  let tests=0,fallback=0,iterating=true,x=12345+workerData.seed
  function loop(){
    if(!iterating)return
    for(let i=0;i<80;i++){
      x=(Math.imul(x,1664525)+1013904223)>>>0
      if(lookup(view,4*(x%(workerData.n/4))))tests++
      else fallback++
    }
    setImmediate(loop)
  }
  parentPort.on('message',({patch,end})=>{
    if(patch)view.extend(patch)
    if(end){
      iterating=false
      for(let i=0;i<workerData.n;i+=4)assert(lookup(view,i))
      global.gc?.()
      parentPort.postMessage({tests,fallback})
    }
  })
  parentPort.postMessage('ready')
  loop()
}else run().catch(e=>{console.error(e);process.exitCode=1})
async function run(){
  const n=Number(process.argv[2]||160000)
  assert(n>=80000&&n%4===0&&n<=500000)
  const ram=new Ram('full'),workers=[]
  const add=i=>ram.push(key(i),+(i%7===0),i%7===0?'pair':'failed','5×12',digest(i),tag(i),i%7===0?5:0,anchor(i))
  for(let i=0;i<n;i++)add(i)
  assert(ram.pages.length>4)
  const before=ram.info()
  let serial=ram.serial
  const local=new View(ram.share())
  let beforeMem,fail
  try{
    for(let j=0;j<2;j++){
      const w=new Worker(__filename,{workerData:{state:ram.share(),n,testing:true,seed:j}})
      workers.push(w)
      w.on('error',e=>{fail=e})
      assert.equal((await once(w,'message'))[0],'ready')
    }
    global.gc?.()
    beforeMem=process.memoryUsage().arrayBuffers
    function sync(){
      const patch=ram.delta(serial);serial=ram.serial
      if(!patch)return
      local.extend(patch)
      for(const w of workers)w.postMessage({patch})
    }
    for(let i=0;i<n;i++){
      if(i%4)ram.hide(key(i),tag(i),+(i%7===0))
      if(i%3000===0){
        if(fail)throw fail
        if(i>n/3)sync()
        await delay(1)
      }
    }
    // Complete within a bounded number of steps. Readers are still active.
    let steps=0
    while(ram.compactStep(768)){
      if(++steps%13===0){sync();await delay(1)}
      assert(steps<5000)
    }
    assert(ram.info().bytes<before.bytes*0.68)
    assert.equal(ram.info().records,n/4)
    for(let i=n;i<n+4096;i++)add(i)
    sync()
    for(let i=0;i<n+4096;i++){
      if(i%4===0||i>=n)assert(lookup(local,i))
      else assert.deepEqual(local.find(tag(i),+(i%7===0),5,key(i)),[])
    }
    if(fail)throw fail
    const reports=await Promise.all(workers.map(async w=>{
      const task=once(w,'message');w.postMessage({end:true})
      return (await task)[0]
    }))
    assert(reports.every(r=>r.tests>0))
    for(let i=0;i<3;i++){global.gc?.();await delay(25)}
    const afterMem=process.memoryUsage().arrayBuffers,after=ram.info()
    console.log(JSON.stringify({n,before,after,beforeMem,afterMem,reports,explicitGC:!!global.gc}))
    if(global.gc)assert(afterMem<beforeMem-2*before.pageBytes,'worker retained old pages')
  }finally{ram.close();await Promise.all(workers.map(w=>w.terminate()))}
}
