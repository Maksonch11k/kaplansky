'use strict'
const assert=require('node:assert/strict')
const {slice,backend,generate}=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const cases=require('../lab/deep-words.json')
assert.equal(backend,'native')
let jumps=0,overlays=0,inherited=0,diffs=0,slices=0,resumed=0
function run(x,start,split){
 const {n,m,E,until}=x
 let cur=start,total=0
 native.reset()
 do{
  const budget=split?101+total%487:65536
  const q=slice(n,m,E,cur,budget,{local:true,until,parallel:split})
  assert(!q.open&&!q.samples.length&&q.tests<=budget)
  assert.equal(q.done,q.cursor===null)
  if(q.cursor)assert.notDeepEqual(cur,q.cursor)
  total+=q.tests
  assert(total<100000)
  if(!split)assert(q.done)
  jumps+=q.stats.byJump||0
  overlays+=q.stats.byOverlay||0
  inherited+=q.stats.byInherited||0
  diffs+=q.stats.byDifference||0
  slices++
  cur=q.cursor
 }while(cur)
 return total
}
for(const x of cases){
 const k=run(x,null,false)
 if(x.from){
  const z=run(x,x.from,false)
  resumed++
  if(x.n===30&&x.m===30){
    assert(x.from.path.length>300&&k<1000&&z===1)
    const same=slice(x.n,x.m,x.E,x.from,1,{local:true,until:x.from})
    assert(same.done&&!same.tests&&!same.open)
    const forged={...x.from,path:x.from.path.slice()}
    forged.path[forged.path.length-1]++
    assert.throws(()=>slice(x.n,x.m,x.E,forged,1,{local:true,until:x.until}),/cursor/)
  }
 }
 run(x,null,true)
}
assert(jumps&&overlays&&inherited&&diffs)
for(const [n,m]of [[3,12],[4,8],[5,6]]){
 generate(n,m,E=>{
  for(const on of [false,true]){
   const q=slice(n,m,E,null,500000,{local:true,differences:on})
   assert(q.done&&!q.open)
  }
 })
}
console.log({intervals:cases.length,resumed,slices,diffs,jumps,overlays,inherited})
