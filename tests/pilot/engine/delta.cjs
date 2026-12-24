'use strict'
// u=(a_0,...,a_{n-1},b_0^-1,...,b_{m-1}^-1).
// D_ab=u_a^-1 u_b, L_ac=u_a u_c^-1. D_ab=D_cd iff L_ac=L_bd.
// Each class is stored as a circular list. Roll back in reverse merge order.
function delta(n,m,{factor=true,parity=true,cosets=true}={}){
 const h=n+m,N=h*h,size=2*N
 if(h>192)throw RangeError('Use this fast path only for n+m <= 192')
 const parent=new Int32Array(size),num=new Int32Array(size),next=new Int32Array(size)
 const rev=new Int32Array(size),src=new Int32Array(size),dst=new Int32Array(size)
 const queue=[],trail=[],succ=new Int32Array(h)
 let reason=''
 for(let i=0;i<size;i++){
    parent[i]=next[i]=i;num[i]=1
    let a=(i%N/h)|0,b=i%h
    src[i]=a;dst[i]=b;rev[i]=(i>=N?N:0)+b*h+a
 }
 function find(i){while(parent[i]!==i)i=parent[i];return i}
 function swap(a,b){let t=next[a];next[a]=next[b];next[b]=t}
 function undo(mark){
    while(trail.length>mark){
       const b=trail.pop(),a=parent[b]
       parent[b]=b;num[a]-=num[b];swap(a,b)
    }
 }
 function fail(r){reason=r;return false}
 function blocked(width,height,steps,longest,other){
    if(steps!==width-2)return false
    if(other>height-4||height<8)return true
    if(width===4&&height<=15||width>=5&&width<=8&&height<=10)return true
    if(longest===width-1&&longest>=2){
       if(height<8||height<=9&&longest>=3)return true
    }
    return false
 }
 function check(a){
    const row=src[a]<n
    if(row!==(dst[a]<n)){
       // Mixed L is a product class, possibly inverted.
       return !parity||num[a]<=2*Math.floor(Math.min(n,m)/2)||fail('parity')
    }

    let rows=0,cols=0,ra=0,rb=0,i=a
    do{
       succ[src[i]]=dst[i]+1
       if(src[i]<n)rows++;else cols++
       i=next[i]
    }while(i!==a)
    let good=true
    do{
       let u=dst[i],t=2
       while(succ[u]&&t<=num[a]+1){u=succ[u]-1;t++}
       if(t>num[a]+1){good=false;break}
       if(src[i]<n)ra=Math.max(ra,t);else rb=Math.max(rb,t)
       i=next[i]
    }while(i!==a)
    if(good&&factor){
       if(rows===n-1||cols===m-1||rows===n-2&&2*ra===n||cols===m-2&&2*rb===m)good=false
    }
    i=a;do{succ[src[i]]=0;i=next[i]}while(i!==a)
    if(!good)return fail('path')
    if(a<N&&cosets&&(blocked(n,m,rows,ra,cols)||blocked(m,n,cols,rb,rows)))return fail('cosets')
    return true
 }
 function push(i,j,p,q){
   reason=''
   queue.length=0
   queue.push(p*h+q,(n+i)*h+n+j)
   while(queue.length){
      let f=queue.pop(),e=queue.pop(),a=find(e),b=find(f)
      if(a===b)continue
      if(num[a]<num[b]){let t=a;a=b;b=t}
      let base=a<N?N:0
      queue.push(rev[e],rev[f])
      let x=a
      do{
         let y=b
         do{
            if(src[x]===src[y]||dst[x]===dst[y])return fail('equal')
            const u=base+h*src[x]+src[y],v=base+h*dst[x]+dst[y]
            if(find(u)!==find(v))queue.push(u,v)
            y=next[y]
         }while(y!==b)
         x=next[x]
      }while(x!==a)
      parent[b]=a;num[a]+=num[b];swap(a,b);trail.push(b)
      if(!check(a))return false
   }
   return true
 }
 function equal(i,j,p,q){return find(p*h+q)===find((n+i)*h+n+j)}
 return {mark:()=>trail.length,undo,push,equal,reason:()=>reason}
}
module.exports={delta}






