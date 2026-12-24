'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs')
const {createRequire}=require('node:module')
const file=require.resolve('../engine/turbo.cjs')
const earlier=Function('module','require',fs.readFileSync(file,'utf8')+'\nreturn earlierLeaves')({},createRequire(file))
const {slice,backend}=require('../engine/turbo.cjs')
const {stream}=require('../large.cjs')
assert.equal(backend,'native')
// Compare the linear criterion with every legal swap of two leaves.
// This slow reference renumbers all colours afresh for each swap.
let cases=0,starts=0
for(const n of [5,6,7,8,10,14,30,64]){
 let k=0
 for(const {edges:E} of stream(n,n+2-(n%2))){
  const A=E.map(e=>e[1]),F=E.map(e=>e[3])
  let less=false
  for(let i=0;i<n&&!less;i++)if(!F.includes(i))
   for(let j=i+1;j<n&&!less;j++)if(!F.includes(j)&&F[i]===F[j]){
    const seen=new Map()
    for(let t=0;t<n;t++){
     const c=A[t===i?j:t===j?i:t]
     if(!seen.has(c))seen.set(c,1+seen.size)
     const d=seen.get(c)
     if(d!==A[t]){less=d<A[t];break}
    }
   }
  assert.equal(earlier(E,n),less)
  cases++;starts+=less
  if(++k===(n>14?36:1700))break
 }
}
assert(starts>500)
let swaps=0,powers=0,precise=0,visits=0
const sample=require('../lab/fronts.json')
for(const {n,m,shape,E,until} of sample){
 const once=slice(n,m,E,null,32768,{local:true,until})
 assert(once.done&&!once.open&&!once.samples.length)
 swaps+=once.stats.bySibling||0;powers+=once.stats.powerChecks||0
 precise+=once.stats.layerChecks||0
 if(n!==30&&n!==40&&n!==64)continue
 let cur=null,count=0
 do{
  const q=slice(n,m,E,cur,73+count%137,{local:true,until,parallel:true})
  assert(!q.open&&q.tests<=73+count%137)
  if(q.cursor)assert.notDeepEqual(cur,q.cursor)
  count+=q.tests;visits++
  assert(count<=60000)
  cur=q.cursor
 }while(cur)
}
assert(swaps&&powers&&precise>powers)
let missing=0
for(const {n,m,E,until} of require('../lab/additional.json')){
 const q=slice(n,m,E,null,32768,{local:true,until})
 assert(q.done&&!q.open)
 // The square bound can now close both of the previous witnesses
 // before missing() runs. Exercise that independent check in isolation.
 if(n===m){
   // The new representative may already close this legacy star.
   // Isolate missing() under the original representative selection.
   const basic=slice(n,m,E,null,32768,{local:true,until,accelerate:false,iso:false})
   assert(basic.done&&!basic.open)
   missing+=basic.stats.byMissing||0
 }else missing+=q.stats.byMissing||0
}
assert(missing>0)
for(const [n,m]of [[3,12],[4,8],[5,6]]){
 const solver=require('../engine/turbo.cjs')
 solver.generate(n,m,E=>{
  for(const on of [false,true]){
   const x=slice(n,m,E,null,100000,{local:true,siblings:on,collect:on,layers:on})
   assert(x.done&&!x.open)
  }
 })
}
for(const [n,m]of [[30,30],[48,64],[64,64]]){
 const g=stream(n,m);g.next()
 const E=g.next().value.edges
 const q=slice(n,m,E,null,5,{local:true})
 assert(q.done&&q.stats.byStart)
 const fixed=slice(n,m,E,null,2,{local:true,fixed:true})
 assert(!fixed.stats.byStart&&!fixed.stats.bySibling&&!fixed.stats.layerChecks)
}
console.log({cases,starts,swaps,powers,precise,visits,missing})
