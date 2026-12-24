const {possible}=require('./pair.cjs')
'use strict'
// A bucket is a set of labels mapped by one source coset to a fixed target coset.
function partition(S,d){
 const g=new Map()
 for(const a of S){
   const b=a%d
   if(!g.has(b))g.set(b,[])
   g.get(b).push(a)
 }
 return g
}
function ok(p){
 const r=p.length
 if(r>7)return true
 const max=Math.max(...p.map(a=>a.hi))
 const f=u=>u.map(z=>z-u[0]).join(',')
 const g=u=>u.map(z=>u.at(-1)-z).reverse().join(',')
 function test(Z,V,d,loose=false){
   const P=Z.flatMap(a=>Array.from(a.values())),Q=V.flatMap(a=>Array.from(a.values()))
   const n=Z.length
   if(P.length!==Q.length||P.length>n*(n-1))return false
   const goal=Q.map(f).sort().join(';')
   const pos=P.map(f).sort().join(';')===goal
   if(loose)return pos||P.map(g).sort().join(';')===goal
   // No reverse edge. Both orientations of the common power are possible.
   if(2*P.length<=n*(n-1)&&Z.every((z,i)=>z.size+V[i].size<=n-1)&&(pos&&possible(Z,V,d,-1,1)||P.map(g).sort().join(';')===goal&&possible(Z,V,d,-1,-1)))return true
   if(!pos||d===2)return false
   for(let c=0;c<d;c++){
     let A=0,total=0
     for(let i=0;i<n;i++){
       let deg=V[i].size
       for(let u of Z[i].keys())if(!V[i].has((u+c)%d))deg++
       if(deg<2||deg>=n){total=0;break}
       if(deg===2)A++
       total+=deg
     }
     if(total&&total%2===0&&A<=n-2&&possible(Z,V,d,c,1))return true
   }
   return false
 }
 outer:for(let d=2;d<=2*max+1;d++){
   const Z=[],V=[]
   for(let i=0;i<r;i++){
     const z=partition(p[i].z,d),v=partition(p[i].v,d)
     if(z.size>=r||v.size>=r)continue outer
     Z.push(z);V.push(v)
   }
   if(test(Z,V,d))return true
   if(r!==5||d>max||Z.some(z=>z.size>=4)||V.some(v=>v.size>=4))continue
   
   for(let i=0;i<5;i++)for(let j=0;j<5;j++)if(i!==j){
     const W=Z.filter((_,k)=>k!==i&&k!==j),T=V.filter((_,k)=>k!==i&&k!==j)
     for(let h=p[i].hi;h<p[i].hi+max;h++){
        const a=partition(p[i].z.concat(p[j].z.map(u=>u+h)),d)
        if(a.size>3)continue
        const b=partition(p[i].v.concat(p[j].v.map(u=>u+h)),d)
        if(b.size>3)continue
        if(test([...W,a],[...T,b],d))return true
     }
   }
 }
 return false
}
module.exports={ok}
if(require.main===module)for(let m=12;m<=15;m++){
 let n=0,r=0,hist=[]
 for(let p of require('./blocks.cjs').plans(3,m))if(ok(p)){n++;if(p.length===4)r++;hist[p.length]=(hist[p.length]||0)+1}
 console.log(m,n,r,hist)
}




