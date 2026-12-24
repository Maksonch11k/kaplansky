'use strict'
const assert=require('node:assert/strict')
const {bouquet}=require('./bouquet.cjs')
const {makeCycles}=require('../engine/cycles4.cjs')
const {reject}=require('../engine/group.cjs')
const C=makeCycles(4,12)
const permutations=a=>a.length?a.flatMap(x=>permutations(a.filter(y=>y!==x)).map(rest=>[x,...rest])):[[]]
const perms=permutations([0,1,2,3])
function canonical(W){
 let best='9'
 for(const X of [W,W.slice().reverse()])for(let i=1;i<W.length;i+=2){
    const repr=X.slice(i).concat(X.slice(0,i)).join('')
    if(repr<best)best=repr
 }
 return best
}
function convert(code){return (code.slice(1)+code[0]).split('').map(Number)}
function edges(W,start=0){
 const l=W.length/2
 return Array.from({length:l},(_,i)=>[start+i,start+(i+1)%l,W[2*i],W[2*i+1]])
}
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
const orbit=new Map(),sample=new Map()
let tested=0,bad=0
for(let length=2;length<=4;length++){
 const W=[]
 function go(i){
  if(i===2*length){
   if(W[0]===W.at(-1))return
   const c=canonical(W)
   if(!orbit.has(c)){
    const repr=perms.map(p=>canonical(W.map(x=>p[x]))).sort()[0]
    orbit.set(c,reject(4,length,edges(convert(repr)),{},{}))
   }
   const fail=orbit.get(c)
   tested++;if(fail)bad++
   verify(edges(W),fail)
   if(!fail)sample.set(c,W.slice())
   return
  }
  for(let r=0;r<4;r++)if(!i||r!==W[i-1]){W[i]=r;go(i+1)}
 }
 go(0)
}
const keys=Array.from(sample.keys()).sort((a,b)=>a.length-b.length||(a<b?-1:1))
const transforms=keys.map(c=>perms.map(p=>keys.indexOf(canonical(convert(c).map(x=>p[x])))))
const first=transforms.map(T=>Math.min(...T))
let seed=938,pairs=0,bans=0
for(let t=0;t<2000;t++){
 seed=seed*16807%2147483647
 let i=seed%keys.length,j=(seed>>9)%keys.length
 if(i===j)continue
 if(first[i]>first[j]||first[i]===first[j]&&i>j)[i,j]=[j,i]
 const A=edges(sample.get(keys[i])),B=edges(sample.get(keys[j]),A.length)
 const k=transforms[i].indexOf(first[i])
 const a=convert(keys[first[i]]),b=convert(keys[transforms[j][k]])
 const fail=bouquet(4,Int32Array.of(2,a.length,...a,b.length,...b))>0
 verify(A.concat(B),fail)
 verify(B.concat(A),fail)
 verify(A.slice(0,-1).concat(B.slice(0,-1),[A.at(-1),B.at(-1)]),fail)
 pairs++;if(fail)bans++
}
// The two equal normalized auxiliary columns must not be required distinct.
assert.equal(bouquet(4,Int32Array.of(2,4,0,1,2,1,4,0,1,2,1)),0)
console.log({tested,bad,pairs,bans})
