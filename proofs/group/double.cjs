'use strict'
// A block polynomial Z has successive exponent gaps 1 or 2.
// Its two slot sets are supp((1+t)Z) and supp((1+t+t^2)Z).
function* double(m){
 const B=[]
 function add(S,k,w){
   const R=new Set(S)
   for(let j=0;j<w;j++)if(!R.delete(k+j))R.add(k+j)
   return R
 }
 function shape(k,w,U,V){
   if(w>m-3)return
   const sorted=T=>[...T].sort((a,b)=>a-b)
   B.push({z:sorted(U),v:sorted(V),hi:k+3,w})
   for(let d=1;d<=2;d++)shape(k+d,w+1,add(U,k+d,2),add(V,k+d,3))
 }
 shape(0,1,new Set([0,1]),new Set([0,1,2]))
 B.sort((a,b)=>b.w-a.w)
 function* pick(first,left,balance,p){
   if(left===0){
     if(!balance&&p.length>=4)yield p
     return
   }
   if(p.length>=m/2||left+p.length<4)return
   for(let i=first;i<B.length;i++){
     const a=B[i]
     if(a.w<=left)yield*pick(i,left-a.w,balance+a.z.length-a.v.length,p.concat(a))
   }
 }
 yield*pick(0,m,0,[])
}
module.exports={double}
