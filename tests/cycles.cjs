'use strict'
const assert=require('node:assert/strict')
const {makeCycles}=require('../engine/cycles.cjs')
const {reject,certificate}=require('../engine/group.cjs')
const maps=[[0,1,2],[0,2,1],[1,0,2],[1,2,0],[2,0,1],[2,1,0]]
const orbit=new Map(),sample=new Map()
function code(W,perms){
 let best='9'
 for(const direction of [W,W.slice().reverse()])for(const P of perms){
  const X=direction.map(x=>P[x])
  for(let i=1;i<W.length;i+=2){
    const repr=X.slice(i).concat(X.slice(0,i)).join('')
    if(repr<best)best=repr
  }
 }
 return best
}
function edges(W,start=0){
 const l=W.length/2
 return Array.from({length:l},(_,i)=>[start+i,start+(i+1)%l,W[2*i],W[2*i+1]])
}
function word(s){return (s.slice(1)+s[0]).split('').map(Number)}
function relation(s){return word(s).map((x,i)=>i%2?x:-x).filter(Boolean)}
const C=makeCycles(3,14)
let trials=0,excluded=0
function verify(E,expected){
 let d=0
 for(const e of E){
  const ok=C.fits(...e)
  C.add(...e);d++
  assert.equal(C.bad(),!ok)
  if(d<E.length)assert(!C.bad())
 }
 assert.equal(C.bad(),!!expected)
 for(const e of E.slice().reverse()){C.remove(...e);assert(!C.bad())}
}
for(let length=2;length<=6;length++){
 const W=[]
 function go(i){
  if(i===2*length){
   if(W[0]===W.at(-1))return
   const c=code(W,maps)
   if(!orbit.has(c))orbit.set(c,reject(3,length,edges(word(c)),{},{}))
   const fail=orbit.get(c)
   trials++;if(fail)excluded++
   const E=edges(W)
   verify(E,fail)
   verify(E.slice().reverse().map(([i,j,p,q])=>[j,i,q,p]),fail)
   if(!fail)sample.set(code(W,[maps[0]]),W.slice())
   return
  }
  for(let r=0;r<3;r++)if(!i||r!==W[i-1]){W[i]=r;go(i+1)}
 }
 go(0)
}
let pairs=0,contradictions=0
const keys=Array.from(sample.keys()).sort((a,b)=>a.length-b.length||(a<b?-1:1))
let seed=938
for(let t=0;t<500;t++){
 seed=seed*16807%2147483647
 let i=seed%keys.length,j=(seed>>9)%keys.length
 if(i===j)continue
 if(i>j)[i,j]=[j,i]
 const a=keys[i],b=keys[j],A=edges(sample.get(a)),B=edges(sample.get(b),A.length)
 const fail=!!certificate(2,[relation(a),relation(b)])
 verify(A.concat(B),fail)
 verify(B.concat(A),fail)
 verify(A.slice(0,-1).concat(B.slice(0,-1),[A.at(-1),B.at(-1)]),fail)
 pairs++;if(fail)contradictions++
}
console.log({trials,excluded,pairs,contradictions})
