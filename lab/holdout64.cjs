'use strict'
// Use only a 6.2.1 build to select unseen roots. Excluded IDs are in the
// manifest so this operation needs no research folders or new solver.
const assert=require('node:assert/strict')
const path=require('node:path')
const {createHash}=require('node:crypto')
const ref=path.resolve(process.argv[2])
const {native}=require(ref+'/engine/backend.cjs'),solver=require(ref+'/engine/turbo.cjs')
const {attach}=require(ref+'/transfer/archive.cjs')
assert.equal(require(ref+'/package.json').version,'6.2.1')
const used=new Set(require('./holdout64-used.json'))
const out=[]
for(const [n,m] of [[6,12],[7,10]]){
 const size=Number(solver.inventory(n,m).chosen)
 let taken=0
 native.reset()
 assert.equal(attach(native),383271)
 for(let j=0;j<800&&taken<32;j++){
   const h=createHash('sha256').update(JSON.stringify(['validation-v64-0317',n,m,j])).digest()
   const i=Math.floor((h.readUInt32LE(0)/4294967296)*size),id=[n,m,i].join('-')
   if(used.has(id))continue
   used.add(id)
   solver.enumerateRange(n,m,i,1,E=>{
     // Alternate intervals at the root and below a 2,048-check cursor.
     let from=null
     if(taken%2){
       const start=solver.slice(n,m,E,null,2048,{local:true})
       assert(!start.open&&!start.samples.length)
       if(!start.cursor)return
       from=start.cursor
     }
     const z=solver.slice(n,m,E,from,4096,{local:true})
     assert(!z.open&&!z.samples.length)
     if(z.tests<1024)return
     out.push({n,m,i,E:structuredClone(E),from,until:z.cursor||null,tests:z.tests})
     console.error(n,m,++taken,i,z.tests)
   })
 }
 assert.equal(taken,32)
}
console.log(JSON.stringify(out))
