'use strict'
const {prove}=require('./external.cjs')

// Two doubletons and two triples. Every gap is strictly less than L.
function* candidates(L,K){
 function list(z,j){
   const s=new Set()
   for(const a of z)for(let k=a;k<a+j;k++)if(!s.delete(k))s.add(k)
   return [...s].sort((a,b)=>a-b)
 }
 function block(z){return {z:list(z,K),v:list(z,L),hi:z.at(-1)+L}}
 const pairs=[],triples=[]
 for(let i=1;i<L;i++){
   pairs.push(block([0,i]))
   for(let j=1;j<L;j++)triples.push(block([0,i,i+j]))
 }
 function* choose(a){
   for(let i=0;i<a.length;i++)for(let j=i;j<a.length;j++)yield [a[i],a[j]]
 }
 for(const a of choose(pairs))for(const b of choose(triples)){
   const p=[...a,...b]
   if(p.reduce((s,t)=>s+t.z.length-t.v.length,0)===0)yield p
 }
}
for(let L=5;L<=7;L++)for(let K=2;K<L;K++)
 console.log(JSON.stringify({L,K,...prove(candidates(L,K))}))
