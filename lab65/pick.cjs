'use strict'
const fs=require('fs'), assert=require('assert/strict')
const sha=s=>require('crypto').createHash('sha256').update(s).digest('hex')
const ref=process.env.REF
const {native}=require(ref+'/engine/backend.cjs'),solver=require(ref+'/engine/turbo.cjs')
const {attach}=require(ref+'/transfer/archive.cjs')
const tasks=[]
for(let [n,m,length,budget] of [[3,40,96,8192],[4,16,48,2048],[5,14,48,2048],[6,12,48,2048],[7,10,48,2048],[8,8,48,2048],[3,38,64,8192],[6,14,64,2048]]){
  const id=n+'x'+m, xs=[],t=performance.now(),k=+solver.inventory(n,m).chosen
  native.reset();assert.equal(attach(native),383271)
  let ids=Array.from({length:k},(_,i)=>[sha('sequence65:'+id+':'+i),i]).sort((a,b)=>a[0]<b[0]?-1:1)
  let skipped=0,steps=0,roots=0
  for(const [,i] of ids){
    let E,from=null
    solver.enumerateRange(n,m,i,1,e=>{E=e});assert(E)
    for(let j=0;j<(n===3?length:12);j++){
      const r=solver.slice(n,m,E,from,budget,{local:true})
      assert(!r.open&&!r.samples.length)
      if(!from&&r.tests<128){skipped++;break}
      if(!from)roots++
      xs.push({n,m,i,E,from,until:r.cursor});steps+=r.tests
      if(xs.length>=length||!r.cursor)break
      from=r.cursor
    }
    if(xs.length>=length)break
  }
  fs.writeFileSync('data/seq'+id+'.json',JSON.stringify(xs))
  console.log({id,k,roots,skipped,steps,items:xs.length,sec:Math.round((performance.now()-t)/100)/10})
  tasks.push({id,xs})
  fs.writeFileSync('data/streams.json',JSON.stringify(tasks))
}

