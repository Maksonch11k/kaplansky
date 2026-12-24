'use strict'
function possible(Z,V,d,c,sign){
  const n=Z.length,P=[],deg=[]
  for(let i=0;i<n;i++){
    let first=P.length
    const used=new Set()
    for(let [k,u] of Z[i]){
       const h=(k+c)%d,v=c<0?undefined:V[i].get(h)
       if(v)used.add(h)
       P.push({i,u,v:v||[],s:v?u[0]-v[0]:null})
    }
    for(let [h,v] of V[i])if(!used.has(h))P.push({i,u:[],v,s:null})
    deg.push(P.length-first)
  }
  function match(a,b){
     if(a.length!==b.length)return false
     for(let k=1;k<a.length;k++){
       if(sign===1?a[k]-a[0]!==b[k]-b[0]:a[k]-a[0]!==b.at(-1)-b[b.length-k-1])return false
     }
     return true
  }
  const opts=P.map((a,i)=>{
    const A=[]
    for(let j=0;j<P.length;j++){
       const b=P[j]
       if(a.i===b.i||deg[a.i]===2&&deg[b.i]===2)continue
       if(a.s!==null&&((a.s-b.s)%(2*d)===0))continue
       if(match(a.u,b.v)&&match(b.u,a.v))A.push(j)
    }
    return A
  })
  const marked=new Uint8Array(P.length),neighbors=new Int32Array(n)
  function go(left,sum){
    if(!left)return true
    let pos=-1,m=Infinity
    for(let j=0;j<P.length;j++)if(!marked[j]){
       let cnt=0
       for(let h of opts[j])if(!marked[h]&&!(neighbors[P[j].i]&(1<<P[h].i))&&(P[j].s===null||sum===null||P[j].s+P[h].s===sum))cnt++
       if(!cnt)return false
       if(cnt<m){m=cnt;pos=j}
    }
    const a=P[pos]
    marked[pos]=1
    for(let j of opts[pos]){
       const b=P[j]
       if(marked[j]||neighbors[a.i]&(1<<b.i))continue
       if(a.s!==null&&sum!==null&&a.s+b.s!==sum)continue
       marked[j]=1
       neighbors[a.i]|=1<<b.i;neighbors[b.i]|=1<<a.i
       if(go(left-2,a.s===null?sum:a.s+b.s))return true
       neighbors[a.i]^=1<<b.i;neighbors[b.i]^=1<<a.i
       marked[j]=0
    }
    marked[pos]=0
    return false
  }
  return go(P.length,null)
}
module.exports={possible}
