'use strict'
// Use the reference tree for boundaries on dimensions outside the first screen.
const {native}=require('../../engine/backend.cjs'),{enumerateRange,inventory,slice}=require('../../engine/turbo.cjs')
const assert=require('node:assert/strict')
const out=[]
for(const m of [14,16,18,20]){
 const n=6
 let N=Number(inventory(n,m).chosen),count=0
 native.reset()
 assert.equal(require('../../transfer/archive.cjs').attach(native),383271)
 for(let t=0;t<N&&count<16;t++){
   const i=(97+337*t)%N
   let E
   enumerateRange(n,m,i,1,q=>E=q)
   assert(E.length===n)
   const z=slice(n,m,E,null,4096,{local:true})
   if(z.open||z.done||!z.cursor)continue
   out.push({n,m,i,E,from:null,until:z.cursor})
   ++count
 }
 assert.equal(count,16)
}
console.log(JSON.stringify(out))
