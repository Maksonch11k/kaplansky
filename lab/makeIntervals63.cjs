'use strict'
// Select roots uniformly by index, using ONLY the reference engine.
const path=require('node:path'), assert=require('node:assert/strict')
const base=path.resolve(process.argv[2])
const {slice,inventory,enumerateRange}=require(path.join(base,'engine/turbo.cjs'))
const {native}=require(path.join(base,'engine/backend.cjs'))
const archive=require(path.join(base,'transfer/archive.cjs'))
let out=[]
// A post-tuning series. Avoid repeated ordinals for very small catalogues.
const audit=process.argv.includes('--audit')
const more=[[3,28],[4,14],[4,16],[5,14],[6,14],[7,12],[8,10],[9,10],[10,12],[12,12]]
for(const [n,m] of audit?more:[[6,10],[7,10],[8,8],[6,12]]){
  const count=Number(inventory(n,m).chosen)
  const seen=new Set()
  let long=0
  for(let j=0;j<80&&long<(audit?4:6);j++){
    const i=Math.floor((j*0.6180339887498949+0.25)%1*count)
    if(audit&&seen.has(i))continue
    seen.add(i)
    enumerateRange(n,m,i,1,E=>{
      native.reset()
      archive.attach(native)
      const z=slice(n,m,E,null,audit?8192:16384,{local:true})
      assert(!z.open)
      if(!z.cursor)return
      out.push({n,m,i,E,until:z.cursor})
      ++long
      console.error(n,m,i,z.tests,z.stats.maxDepth)
    })
  }
  assert(long>0)
}
console.log(JSON.stringify(out))
