'use strict'
const {prove,plans,signature}=require('./external.cjs')
const assert=require('node:assert/strict')
// Both words begin at 0. For a cost bound, each of three other blocks
// has at least two terms on each side.
function* enumerate(L,K,m){
 const pool=[]
 const P=(1<<L)-1, Q=(1<<K)-1
 function next(z,v,u,r){
   if(z.length>m-6||v.length>m-6)return
   if(!r){
    pool.push({z,v,hi:u});return
   }
   if(r&1){
     next([...z,u],v,u+1,(r^P)>>1)
     next(z,[...v,u],u+1,(r^Q)>>1)
   }else{
     next(z,v,u+1,r>>1)
     next([...z,u],[...v,u],u+1,(r^P^Q)>>1)
   }
 }
 next([0],[0],1,(P^Q)>>1)
 function* rec(p,i,a,b){
   if(!a&&!b){
    if(m===12){
      if(p.length>=4&&p.reduce((s,t)=>s+t.z.length+t.v.length-2*t.z.filter(x=>t.v.includes(x)).length,0)>12)yield p
    }else if(p.length===5){
      assert(p.every(t=>t.z[1]===K&&t.v[1]===L))
    }else if(p.length===4)yield p
    return
   }
   if(Math.min(a,b)<2*Math.max(1,4-p.length))return
   for(let j=i;j<pool.length;j++){
    const t=pool[j]
    if(t.z.length<=a&&t.v.length<=b)yield*rec([...p,t],j,a-t.z.length,b-t.v.length)
   }
 }
 assert(pool.every(t=>t.z.length>=2&&t.v.length>=2))
 yield* rec([],0,m,m)
}
for(const [L,K] of [[4,3],[5,2],[5,3],[3,2]])for(let m=L===3?12:8;m<=(L===3?12:10);m++){
 if((L+K)&m&1)continue
 const cases=[...enumerate(L,K,m)]
 if(m===12)assert.deepEqual(cases.map(signature).sort(),[...plans()].map(signature).sort())
 console.log(JSON.stringify({L,K,m,...prove(cases)}))
}
