'use strict'
const assert=require('node:assert/strict')
const {bouquet,makeCycles}=require('../engine/bouquet.cjs')
const native=require('../engine/backend.cjs').native
let rng=777
function random(m){rng=rng*16807%2147483647;return rng%m}
function cycle(n,L){
 const w=[]
 for(let i=0;i<2*L;i++){
  let t
  do{t=random(n)}while(t===w[i-1]||i+1===2*L&&t===w[0])
  w.push(t)
 }
 return w
}
function normalize(words){
 const row=new Map()
 const a=[words.length]
 for(const w of words){
  a.push(w.length)
  for(const p of w){
   if(!row.has(p))row.set(p,row.size)
   a.push(row.get(p))
  }
 }
 return Int32Array.from(a)
}
for(const n of [4,5,6,7,9]){
 const k=Math.min(n-2,5),m=3*k,C=makeCycles(n,m,k,native)
 let count=0
 for(let r=0;r<500;r++){
  const saved=[],W=[]
  for(let i=0;i<k;i++){
   const L=random(2)+2,w=cycle(n,L),edges=[]
   for(let j=0;j<L;j++)edges.push([3*i+j,3*i+(j+1)%L,w[2*j],w[2*j+1]])
   // First encounter of a cycle starts at its newly added edge.
   W.push(w.slice(-2).concat(w.slice(0,-2)))
   for(const e of edges){
    const ok=C.fits(...e)
    saved.push(e);C.add(...e)
    assert.equal(!C.bad(),ok)
   }
  }
  const input=normalize(W),fail=bouquet(n,input)>0
  if(native)assert.equal(native.bouquet(n,input)>0,fail)
  assert.equal(C.bad(),fail)
  if(fail)count++
  for(const e of saved.reverse()){C.remove(...e);assert(!C.bad())}
 }
 console.log({n,k,count})
}
