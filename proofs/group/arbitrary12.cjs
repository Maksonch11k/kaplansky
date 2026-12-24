'use strict'
const assert=require('node:assert/strict')
const {prove}=require('./external.cjs')

function* enumerate(P,Q) {
 const base=2**24
 function xor(x,y){
   return ((x%base)^(y%base))+base*(Math.floor(x/base)^Math.floor(y/base))
 }
 assert(P>0&&Q>0&&P<2**48&&Q<2**48)
 const pool=[]
 function next(z,v,u,r){
   if(z.length+v.length>9)return
   if(!r){
    if(z.length+v.length>=5)pool.push({z,v,hi:u})
    return
   }
   if(r&1){
     next([...z,u],v,u+1,Math.floor(xor(r,P)/2))
     next(z,[...v,u],u+1,Math.floor(xor(r,Q)/2))
   }else{
     next(z,v,u+1,r/2)
     next([...z,u],[...v,u],u+1,xor(xor(r,P),Q)/2)
   }
 }
 next([0],[0],1,xor(P,Q)/2)
 function* rec(p,i,a,b){
   if(a<4-p.length||b<4-p.length)return
   if(p.length===4){
     if(!a&&!b)yield p
     return
   }
   for(let j=i;j<pool.length;j++){
    const t=pool[j]
    if(t.z.length+t.v.length>a+b-5*(3-p.length))continue
    yield*rec([...p,t],j,a-t.z.length,b-t.v.length)
   }
 }
 yield* rec([],0,12,12)
}
function gcd(a,b){return b?gcd(b,a%b):a}
const total={pairs:0,forms:0,go:0,calls:0,matches:0,lifts:0}
if(require.main===module)for(let w=2;w<=36;w++){
 let cnt=0,n=0
 for(let c=1;c<=w;c++)for(let b=2;b<=w;b++)for(let a=1;2*a<=b;a++){
   if(Math.max(b,c)!==w||gcd(gcd(a,b),c)!==1)continue
   const cases=[...enumerate(1+2**a+2**b,1+2**c)]
   cnt+=cases.length;n++
   const res=prove(cases)
   for(const k of ['go','calls','matches','lifts'])total[k]+=res[k]
 }
 total.pairs+=n
 total.forms+=cnt
 if(w===36)console.log(JSON.stringify({...total,open:0,done:true}))
}
module.exports={enumerate}
