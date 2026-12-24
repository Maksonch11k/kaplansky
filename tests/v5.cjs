'use strict'
const assert=require('node:assert/strict')
const solver=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const {symmetries}=require('../engine/plan.cjs')
const {stream}=require('../large.cjs')
assert(native)
let forms=0,perms=0,reduced=0
function images(f,E,flags){
  const out=new Set(),sym=symmetries(f,Infinity,flags)
  if(flags)reduced+=sym.length
  else perms+=sym.length
  for(const a of sym){
    const map=new Map()
    out.add(Array.from(a,k=>{
      const c=E[k][1]
      if(!map.has(c))map.set(c,map.size)
      return map.get(c)
    }).join(','))
  }
  return out
}
for(const n of [4,5,6,7,8]){
 let count=0
 for(const {edges:E} of stream(n,n+2-(n%2))){
  const f=E.map(e=>e[3]),priv=E.map(e=>E.filter(t=>t[1]===e[1]).length===1)
  assert.deepEqual(images(f,E,null),images(f,E,priv))
  forms++
  if(++count>=210)break
 }
}
assert(reduced<perms)
const sizes=[[16,24],[30,30],[32,512],[64,64],[65,74],[100,100],[100,128],[128,128]]
for(const [n,m]of sizes){
 // The old first square star now contradicts the trace lemma. Keep
 // exercising its original cursors with acceleration off, then rerun the
 // full streaming comparison on a different live square star.
 const initial=stream(n,m).next().value.edges
 const cases=n===m?[[initial,false],[initial.map(([i,j,p,q])=>[i,j,p,p>=n/2?1:q]),true]]:[[initial,true]]
 if(n===m){
   const z=solver.slice(n,m,initial,null,1,{local:true})
   assert(z.done&&z.tests===1&&z.stats.byMap===1)
 }
 for(const [E,accelerate] of cases){
 const run=(cursor,k,stream,until=null)=>{
   native.reset()
   const r=solver.slice(n,m,E,cursor,k,{local:true,stream,parallel:true,until,accelerate})
   assert(!r.open&&!r.samples.length)
   return r
 }
 let cur=null
 for(const k of [1,13,71,193,687]){
   const a=run(cur,k,true),b=run(cur,k,false)
   assert.deepEqual([a.cursor,a.tests,a.done],[b.cursor,b.tests,b.done])
   assert(a.cursor&&a.tests===k)
   const z=run(cur,k+1,true,a.cursor)
   assert(z.done&&z.tests===k)
   for(const c of a.cuts.slice(0,3)){
     const q=run(c.cursor,1,false,c.cursor)
     assert(q.done&&!q.tests)
   }
   cur=a.cursor
 }
 }
}
for(const [n,m]of [[129,130],[100,165],[32,513]])assert.throws(()=>solver.slice(n,m,[],null,1),RangeError)
// Do not defer balancing merely because there are many short names.
// The two-centre prefix previously traversed >500k nodes when deferred.
for(const x of require('../lab/long.json')){
  if(x.shape!=='two'&&x.shape!=='fan')continue
  native.reset()
  const z=solver.slice(x.n,x.m,x.E,null,65536,{local:true,until:x.until})
  assert(z.done&&!z.open&&!z.samples.length)
}
let poly=0,chart=0,atlas=0,resumed=0
const {createHash}=require('node:crypto')
for(const x of require('../lab/later.json')){
 const {n,m,E,start,end}=x
 const mark=path=>path&&({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
 const until=mark(end),s=mark(start),summary={}
 const z=solver.slice(n,m,E,s,500000,{until,local:true,summary})
 assert(z.done&&!z.open&&!z.samples.length)
 poly+=z.stats.byPolynomial||0;chart+=z.stats.byChart||0;atlas+=z.stats.byAtlas||0
 if(z.stats.byPolynomial){assert.equal(summary.wide,false);assert.equal(summary.maxFull,m)}
 if(z.tests===1&&z.stats.byPolynomial)resumed++
}
// Keep every historical cursor. Some now close above the old check.
// Also exercise all three mechanisms on non-trivial remaining prefixes.
for(const x of [require('../lab/ap64.json')[0],require('../lab/trees64.json')[10]]){
 const {n,m,E,from,until}=x,summary={}
 native.reset()
 const z=solver.slice(n,m,E,from,65536,{until,local:true,summary})
 assert(z.done&&!z.open&&!z.samples.length)
 poly+=z.stats.byPolynomial||0;chart+=z.stats.byChart||0;atlas+=z.stats.byAtlas||0
 if(z.stats.byPolynomial){assert.equal(summary.wide,false);assert.equal(summary.maxFull,m)}
}
assert(poly&&chart&&atlas)
console.log({forms,perms,reduced,extended:sizes.length,poly,chart,atlas,resumed})
