'use strict'
// General F2 solver, group operations derived from round13/kap13.cjs.
// The first row and first column are normalised to the identity.

const inv=w=>w.slice().reverse().map(x=>-x)
function red(w){
 let t=[]
 for(let a of w)if(a){if(t.length&&t[t.length-1]===-a)t.pop();else t.push(a)}
 return t
}
const {coordinates,duplicates}=require('./coordinates.cjs')
function root(w){w=red(w);while(w.length&& w[0]==-w.at(-1))w=w.slice(1,-1);for(let n=1;n<=w.length/2;n++)if(w.length%n==0 && w.every((x,j)=>x==w[j%n]))return w.slice(0,n);return w}
function cyc(w,k){return w.slice(k).concat(w.slice(0,k))}
function simplify(R){
 R=R.map(root).filter(w=>w.length)
 for(let rounds=0;rounds<32;rounds++){
  let change=false
  outer:for(let i=0;i<R.length;i++)for(let j=0;j<R.length;j++)if(i!==j&&R[i].length<=R[j].length){
   let a=R[i],b=R[j]
   for(let v of [a,inv(a)])for(let k=0;k<a.length;k++)for(let l=0;l<b.length;l++){
     if(v[k]!==b[l])continue
     let m=1
     while(m<a.length&&v[(k+m)%a.length]===b[(l+m)%b.length])m++
     if(m*2<=a.length)continue
     R[j]=root(inv(cyc(v,k).slice(m)).concat(cyc(b,l).slice(m)))
     if(!R[j].length)R.splice(j,1)
     change=true;break outer
   }
  }
  if(!change)break
 }
 return R
}
function Tietze(V){
 let {G,R}=V
 while(true){
  R=simplify(R)
  let c=Infinity,pick=null
  for(let w of R)for(let x of w)if(w.length<c&&w.filter(y=>Math.abs(y)===Math.abs(x)).length===1){pick=[w,x];c=w.length}
  if(!pick)break
  let [w,x]=pick,i=w.indexOf(x),y=w.slice(i+1).concat(w.slice(0,i)),z=inv(y)
  R=R.map(v=>red(v.flatMap(t=>t===x?z:t===-x?y:t)).map(t=>Math.abs(t)===G?Math.sign(t)*Math.abs(x):t))
  --G
 }
 return {G,R}
}
function improve(V,depth=8){
 let f=v=>v.R.reduce((t,w)=>t+w.length,0)+200*v.G
 let cur=Tietze(V)
 for(let d=0;d<depth;d++){
   let best=cur
   for(let x=1;x<=cur.G;x++)for(let y=1;y<=cur.G;y++)if(x!==y)for(let sign of [1,-1])for(let dir of cur.G===2?[1]:[1,-1]){
     let a=dir*x,b=sign*y
     let R=cur.R.map(w=>w.flatMap(t=>t===a?[a,b]:t===-a?[-b,-a]:t))
     let next=Tietze({G:cur.G,R})
     if(f(next)<f(best))best=next
   }
   if(best===cur)break
   cur=best
 }
 return cur
}
function kind(V){
 if(V.G<=1)return 'cyclic'
 if(V.G!==2)return
 for(let w of V.R)if(w.length>0){
   if(w.length<=4)return 'short'
   for(let k=0;k<w.length;k++){
     let a=w.slice(k).concat(w.slice(0,k)),i=2
     if(Math.abs(a[0])===Math.abs(a[1]))continue
     while(i<a.length&&a[i]===a[1])i++
     if(a[i]!==-a[0]||i+1>=a.length)continue
     if(Math.min(i-1,a.length-i-1)===1&&a.slice(i+1).every(y=>Math.abs(y)===Math.abs(a[1])))return 'BS'
   }
 }
}
// Forest roots past column 0 are separate variables.
// A local checker for arbitrary finite alphabets. Vertex 0 is the absent arc.
// Unsigned low 16 bits encode an actual name, high 16 the exponent of the marker.
function table(rank,limit=256){
 if(!Number.isInteger(rank)||rank<1||rank>0x100000||!Number.isInteger(limit)||limit<1||limit>65534)throw RangeError('arena')
 const width=rank*2
 const A=new Int32Array((limit+1)*width),F=new Int32Array(limit+1)
 const Q=new Int32Array((limit+1)*width*3+6)

 let n=0,calls=0,names=0,finite=0,conflict=0
 function unit(){
   ++n; F[n]=0
   let i=n*width
   if(width===4){A[i]=A[i+1]=A[i+2]=A[i+3]=0}
   else for(let j=0;j<width;j++)A[i+j]=0
   return n
 }
 function put(a,s,b,d){
   A[a*width+s]=d|b
   A[b*width+(s^1)]=(-d)|a
 }
 function find(i){
   let p=F[(i&65535)]
   while(p){i=((i&-65536)+p)|0;p=F[(i&65535)]}
   return i
 }
 function unite(x,y,d){
   let top=3;Q[0]=x;Q[1]=y;Q[2]=d
   while(top){
     let e=Q[--top],v=find(Q[--top]),u=find(Q[--top])
     let a=(u&65535),b=(v&65535)
     e=(e+(v&-65536)-(u&-65536))|0
     if(a===b){if(e!==0)return true;continue}
     if(a<b){let z=a;a=b;b=z;e=(-e)|0}
     F[a]=b|e
     for(let j=a*width,i=b*width,stop=j+width;j<stop;j++,i++){
        const w=A[j]
        if(!w)continue
        const z=A[i]
        if(!z)A[i]=w-e
        else{
          Q[top++]=w
          Q[top++]=z
          Q[top++]=e
        }
     }
   }
   return false
 }
 function scan(v,w,cap,full){
   let x=v,y=v,l=0,h=w.length,j
   while(l<h&&(j=A[(x&65535)*width+w[l]])){
      l++;x=((x&-65536)+j)|0
      while(j=F[x&65535])x=((x&-65536)+j)|0
   }
   while(l<h&&(j=A[(y&65535)*width+(w[h-1]^1)])){
      h--;y=((y&-65536)+j)|0
      while(j=F[y&65535])y=((y&-65536)+j)|0
   }
   let d=((y&-65536)-(x&-65536))|0
   x=(x&65535);y=(y&65535)
   if(full){
     if(n+h-l-1>cap)return -1
     while(l+1<h){
       let s=w[l++],r
       if(width===4){r=++n;F[r]=0;let u=r*4;A[u]=A[u+1]=A[u+2]=A[u+3]=0}
       else r=unit()
       A[x*width+s]=r;A[r*width+(s^1)]=x
       if(x===y&&s===(w[h-1]^1)){h--;y=r}
       x=r
     }
   }
   if(l===h){
     if(x===y)return +(d!==0)
     return +unite(x,y,d)
   }
   if(l+1===h)put(x,w[l],y,d)
   return 0
 }
 function prove(R,base,cap=limit,rounds=1){
   if(cap>limit||cap<1||!Number.isInteger(cap)||base<0||base>=width||!Number.isInteger(base))throw RangeError('budget or marker')
   calls++;n=0
   if(!R.length)return false
   unit()
   put(1,base,1,1<<16)
   let i=1
   outer:for(;i<=n;i++){
     if(F[i])continue
     let z=i*width,done=0
     for(let pass=0;pass<(R.length<=30?2:1);pass++)for(let r=0;r<R.length&&!F[i];r++){
        const w=R[r]
        if(R.length<=30){
          if(!pass&&!A[z+w[0]]&&!A[z+(w[w.length-1]^1)]&&w.length!==1)continue
          if(pass&&(done>>r&1))continue
          done|=1<<r
        }
        let v=scan(i,w,cap,true)
        if(v>0){conflict++;names+=n;return true}
        if(v<0)break outer
     }
     if(F[i])continue
     let count=0
     for(let j=z;j<z+width;j++)if(!A[j])count++
     if(n+count>cap)break
     for(let j=0;j<width;j++)if(!A[z+j])put(i,j,unit(),0)
   }
   names+=n
   for(let q=0;q<rounds;q++)for(let j=i;j<=n;j++){
     let z=j*width
     for(let r=0;r<R.length&&!F[j];r++){
       const w=R[r]
       if(!A[z+w[0]]&&!A[z+(w[w.length-1]^1)]&&w.length!==1)continue
       if(scan(j,w,cap,false)>0){conflict++;return true}
     }
   }
   for(let j=1;j<=n;j++)if(!F[j]){
      for(let t=j*width,end=t+width;t<end;t++)if(!A[t])return false
   }
   finite++
   return true
 }
 function compile(word){
   if(!word.length)throw Error('empty relation')
   return Int32Array.from(word,x=>{
      if(!Number.isInteger(x)||!x||Math.abs(x)>rank)throw Error('bad generator')
      return (Math.abs(x)-1)*2+(x<0)
   })
 }
 return {prove,compile,stats:()=>({calls,names,finite,conflict})}
}

// These two certificates depend only on a presentation and not on n or m.
// Every generator is the value of an original nonidentity normalised letter.
// With a disconnected column graph the extra letters are roots b_j (j>0).
// The subgroup generated by these letters contains the entire row support.
// A complete coset table proves virtual cyclicity. A potential contradiction
// instead kills a known nonidentity marker. Dropping relations only weakens
// either certificate; dropping generators without a proof would be unsound.
const engines = new Map()
const tableLimit = 96
function certificate(rank, R) {
  if (rank === 2 && kind(improve({G:rank, R}))) return 'solvable'
  if (rank > 0x100000) return null
  let engine = engines.get(rank)
  if (!engine) {
    // Limit cached table storage, not search depth or the number of nodes.
    if (engines.size >= 24) engines.delete(engines.keys().next().value)
    engine = table(rank, tableLimit)
    engines.set(rank, engine)
  }
  const rels = R.map(engine.compile).sort((a,b) => a.length-b.length)
  for (let j=0; j<rank; ++j) {
    if (engine.prove(rels, 2*j, tableLimit)) return 'failed'
  }
  return null
}

function reject(n, active, pairs, stats, hooks) {
  const {A,B,G,R:original} = coordinates(n, active, pairs)
  if (duplicates(A) || duplicates(B)) {
    stats.collision++
    return true
  }
  const rank = G.length
  if (rank < 2) {
    stats.solvable++
    return true
  }
  if (!original.length) return false
  const indices = new Map(G.map((g,i) => [g,i+1]))
  const R = original.map(w => w.map(v => {
    const j = indices.get(Math.abs(v))
    if (j === undefined) throw Error('missing generator')
    return j*Math.sign(v)
  }))
  // The host memo is trusted local state. R must be treated as read-only.
  let reason = hooks.lookup?.(rank, R)
  // A past inconclusive check may skip only the checker. The tree
  // must still descend and export every unresolved full pairing.
  if (reason === 'unknown') {
    stats.memoHits++
    return false
  }
  if (reason === 'failed' || reason === 'solvable') {
    stats.memoHits++
  } else {
    reason = certificate(rank, R)
    if (!reason) {
      if (hooks.onUnknown) {
        hooks.onUnknown(rank, R)
        stats.memoStores++
      }
      return false
    }
    if (hooks.record) {
      hooks.record(rank, R, reason)
      stats.memoStores++
    }
  }
  stats[reason]++
  return true
}

module.exports = {reject,certificate}
