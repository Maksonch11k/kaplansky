'use strict'
// Test modular buckets of each coset, also allowing 2 or 3 blocks in one coset.
function merged(p,d){
  const n=p.length
  const MOD=32
  const z=p.map((a,i)=>a.z.map(u=>u+i*MOD))
  const v=p.map((a,i)=>a.v.map(u=>u+i*MOD))
  function buckets(i,s){
    let A=new Map(), B=new Map()
    for(let [m,S] of [[A,z[i]],[B,v[i]]])for(let x of S){
       let j=(x%MOD+s)%d
       if(!m.has(j))m.set(j,[])
       m.get(j).push(x)
    }
    return [A,B]
  }
  const base=p.map((a,i)=>buckets(i,0))
  const M=base.map(([a,b])=>Math.max(a.size,b.size))
  if(M.some(k=>k>=n-1))return false
  let A=[],B=[]
  function can(s,sign){
    const P=[],deg=[]
    for(let i=0;i<A.length;i++){
      const used=new Set()
      let j=P.length
      for(let [h,X] of A[i]){
        const k=(h+s)%d,Y=s<0?null:B[i].get(k)
        if(Y)used.add(k)
        P.push([i,X,Y||[]])
      }
      for(let [k,Y] of B[i])if(!used.has(k))P.push([i,[],Y])
      let count=P.length-j
      if(count<2||count>=A.length)return false
      deg.push(count)
    }
    if(P.length%2)return false
    const adj=new Int32Array(A.length)
    function comp(X,Y){
      if(X.length!==Y.length)return false
      if(X.length<2)return true
      let x=Math.floor(X[0]/MOD)===Math.floor(X.at(-1)/MOD)
      let y=Math.floor(Y[0]/MOD)===Math.floor(Y.at(-1)/MOD)
      if(!x||!y)return true
      for(let k=1;k<X.length;k++)if(X[k]-X[0]!== (sign===1?Y[k]-Y[0]:Y.at(-1)-Y[Y.length-k-1]))return false
      return true
    }
    function gap(X,Y){
      if(!X.length||!Y.length)return null
      if(Math.floor(X[0]/MOD)!==Math.floor(X.at(-1)/MOD))return null
      if(Math.floor(Y[0]/MOD)!==Math.floor(Y.at(-1)/MOD))return null
      if(Math.floor(X[0]/MOD)!==Math.floor(Y[0]/MOD))return null
      return X[0]-Y[0]
    }
    const gaps=P.map(([i,X,Y])=>gap(X,Y))
    const opts=[]
    for(let i=0;i<P.length;i++){
      let m=0
      for(let j=0;j<P.length;j++){
        const [u,X,Y]=P[i],[v,U,V]=P[j]
        if(u===v||deg[u]===2&&deg[v]===2)continue
        if(gaps[i]!==null&&gaps[j]!==null&&(gaps[i]-gaps[j])%(2*d)===0)continue
        if(comp(X,V)&&comp(Y,U))m|=1<<j
      }
      if(!m)return false
      opts.push(m)
    }
    function go(mask,sum){
       if(!mask)return true
       const i=31-Math.clz32(mask&-mask),u=P[i][0]
       for(let rest=opts[i]&mask;rest;rest&=rest-1){
         const j=31-Math.clz32(rest&-rest),v=P[j][0]
         if(adj[u]&(1<<v))continue
         const q=gaps[i]===null||gaps[j]===null?sum:gaps[i]+gaps[j]
         if(sum!==null&&q!==sum)continue
         adj[u]|=1<<v;adj[v]|=1<<u
         if(go(mask^(1<<i)^(1<<j),q))return true
         adj[u]^=1<<v;adj[v]^=1<<u
       }
       return false
    }
    return go((1<<P.length)-1,null)
  }
  function check(){
    let w=0,t=0,h=0
    for(let i=0;i<A.length;i++){
       w+=A[i].size;t+=B[i].size
       h=Math.max(h,A[i].size+B[i].size)
    }
    if(w!==t)return false
    const P=A.flatMap(a=>Array.from(a.values(),x=>x.length)).sort()
    const Q=B.flatMap(a=>Array.from(a.values(),x=>x.length)).sort()
    for(let i=0;i<P.length;i++)if(P[i]!==Q[i])return false
    if(h<A.length&&(can(-1,1)||can(-1,-1)))return true
    if(d===2)return false
    for(let c=0;c<d;c++)if(can(c,1))return true
    return false
  }
  const all=p.map((a,i)=>Array.from({length:d},(_,j)=>buckets(i,j)))
  const join=(X,Y)=>{
    let a=new Map(X)
    for(let [k,x] of Y)a.set(k,X.has(k)?X.get(k).concat(x):x)
    return a
  }
  function go(i,r){
    if(A.length+n-i<r)return false
    if(i===n)return check()
    if(A.length<r){
      A.push(base[i][0]);B.push(base[i][1])
      if(go(i+1,r))return true
      A.pop();B.pop()
    }
    if(A.length+n-i>r)for(let k=0;k<A.length;k++){
       let a=A[k],b=B[k]
       for(let [x,y] of all[i]){
         const u=join(a,x)
         if(u.size>=r)continue
         const v=join(b,y)
         if(v.size>=r)continue
         A[k]=u;B[k]=v
         if(go(i+1,r))return true
         A[k]=a;B[k]=b
       }
    }
    return false
  }
  for(let r=n-1;r>=4;r--)if(M.every(k=>k<r)&&go(0,r))return true
  return false
}
function viable(p){
 if(require('./distinct.cjs').ok(p))return true
 if(p.length<=5)return false
 if(p.length>=7)return true
 if(p.every(x=>x.z.length+x.v.length<p.length))return true
 for(let d=2;d<=2*Math.max(...p.map(a=>a.hi));d++)if(merged(p,d))return true
 return false
}
module.exports={ok:viable,merged}
if(require.main===module)for(let m of [14,15]){
 let hist=[],start=performance.now()
 for(let p of require('./blocks.cjs').plans(3,m))if(p.length>=6&&viable(p))hist[p.length]=(hist[p.length]||0)+1
 console.log(m,hist,performance.now()-start)
}

