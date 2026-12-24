'use strict'
const {plans}=require('./blocks.cjs')
const {runPlans}=require('./run.cjs')
const {ok,merged}=require('./merge.cjs')

// Enumerate all (L,K) forms, grouped into nondecreasing shape index lists.
function* multi(L,K,m){
 const B=[]
 function poly(Z,length){
    const R=new Set()
    for(const z of Z)for(let k=z;k<z+length;k++)if(!R.delete(k))R.add(k)
    return Array.from(R).sort((a,b)=>a-b)
 }
 function shape(Z){
    B.push({z:poly(Z,K),v:poly(Z,L),hi:Z.at(-1)+L,w:Z.length})
    if(Z.length<m-3)for(let d=1;d<L;d++)shape(Z.concat(Z.at(-1)+d))
 }
 shape([0])
 B.sort((a,b)=>b.w-a.w)
 function* pick(first,left,balance,p){
   if(left===0){
     if(!balance&&p.length>=4)yield p
     return
   }
   if(p.length>=Math.floor(m/2)||left+p.length<4)return
   for(let i=first;i<B.length;i++){
     const a=B[i]
     if(a.w<=left)yield*pick(i,left-a.w,balance+a.z.length-a.v.length,p.concat(a))
   }
 }
 yield*pick(0,m,0,[])
}
function possibleMulti(p){
 if(ok(p))return true
 if(p.length===5){
   // Disjoint residue sets in a merged pair could occur with d<=M.
   // Test all partitions modulo d, ignoring unconstrained absolute offsets.
   for(let d=2;d<=Math.max(...p.map(a=>a.hi));d++)if(merged(p,d))return true
 }
 return false
}

function solveShort(L,K,m,limit=1e7){
 if(![L,K,m].every(Number.isInteger)||K<1||L<=K||L+K>8||L+K<6||![8,9,10].includes(m))throw RangeError("proof range")
 return runPlans(10*L+K,m,limit,K===1?plans(L,m):multi(L,K,m),K===1?ok:possibleMulti)
}
module.exports={solveShort,multi,possibleMulti}
if(require.main===module){
 for(let n=6;n<=8;n++)for(let K=1;2*K<n;K++)for(let m=8;m<=10;m++){
   let x=solveShort(n-K,K,m)
   console.log(JSON.stringify(x))
   if(!x.done||x.open!==0)throw Error("Inconclusive")
 }
}
