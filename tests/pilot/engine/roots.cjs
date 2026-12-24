'use strict'
// General F2 solver, canonical functional digraphs from round13/kap13.cjs.
// Unlabelled functional digraphs without loops, enumerated by size.
// No bound on orders is encoded. The output itself grows exponentially.
function factorial(n){let a=1n;for(let i=2;i<=n;i++)a*=BigInt(i);return a}
function sym(list){
  let a=1n,r=1
  for(let i=0;i<list.length;i++){
    r=i&&list[i]===list[i-1]?r+1:1
    a*=BigInt(r)*list[i].aut
  }
  return a
}
function multiset(items,size,visit){
   const path=[]
   function go(i,s){
      if(!s){visit(path.slice());return}
      for(let j=i;j<items.length&&items[j].n<=s;j++){
         path.push(items[j]);go(j,s-items[j].n);path.pop()
      }
   }
   go(0,size)
}
function roots(n,visit){
 if(!Number.isSafeInteger(n)||n<2)throw RangeError('rows')
 const T=[],C=[]
 for(let k=1;k<n;k++){
   let more=[]
   multiset(T,k-1,A=>more.push({n:k,A,aut:sym(A)}))
   for(let item of more)T.push(item)
 }
 let L=[]
 function cycle(size,first){
    if(L.length>1){
      let shifts=1
      for(let j=1;j<L.length;j++){
        if(L[j]>L[0])continue
        let t=1
        while(t<L.length&&L[t]===L[(t+j)%L.length])t++
        if(t===L.length)shifts++
        else if(L[t]>L[(t+j)%L.length]){shifts=0;break}
      }
      if(shifts)C.push({n:size,A:L.map(i=>T[i]),aut:L.reduce((p,i)=>p*T[i].aut,BigInt(shifts))})
    }
    for(let i=first;i<T.length&&T[i].n+size<=n;i++){
       L.push(i);cycle(size+T[i].n,L[0]);L.pop()
    }
 }
 cycle(0,0)
 C.sort((a,b)=>a.n-b.n)
 const N=factorial(n)
 let count=0,total=0n
 multiset(C,n,items=>{
    const f=[],cycles=[]
    function tree(q,t){
       for(let ch of t.A){let p=f.length;f.push(q);tree(p,ch)}
    }
    for(let c of items){
       let j=f.length,k=c.A.length
       cycles.push(Array.from({length:k},(_,i)=>j+i))
       for(let i=0;i<k;i++)f.push(j+(i+1)%k)
       c.A.forEach((v,i)=>tree(j+i,v))
    }
    const aut=sym(items)
    if(N%aut!==0n)throw Error('stabilizer')
    const weight=N/aut
    total+=weight
    count++
    visit({f,cycles,weight})
 })
 if(total!==BigInt(n-1)**BigInt(n))throw Error('orbit sum')
 return {count,total}
}
function describe(f){
 const a=f.map(()=>0)
 for(let q of f)a[q]++
 let open=0,marked=0
 for(let p=0;p<f.length;p++){
   if(f[f[p]]!==p)open++
   if(f[f[p]]!==p||a[p]!==1)marked++
 }
 return {a,open,marked}
}
function sizes({f,cycles},m){
 const b=Math.min(m-1,f.length),{a}=describe(f)
 const out=[0n]
 for(let x=1;x<=b;x++){
   let z=1n,X=BigInt(x)
   for(let p of a)for(let y=0;y<p;y++)z*=BigInt(x-y)
   for(let c of cycles){
      let q=X**BigInt(c.length-1)
      if(z%q!==0n)throw Error('cycle denominator')
      z=z/q*(q-1n)
   }
   let mult=1n
   for(let y=1;y<x;y++){mult*=BigInt(x-y+1);z-=mult*out[y]}
   if(z<0n||z%factorial(x))throw Error('colour count')
   out.push(z/factorial(x))
 }
 return out
}
// Exact generation of blocks, canonical only in the exterior column names.
// A representative map f is retained even if it admits automorphisms.
function allowed(t,m){
   let n=t.f.length
   let special=n===6&&m===10||n===10&&m===6
   let {open,marked,a}=describe(t.f)
   return (special?open:marked)*m>=3*n&&a.every(d=>d<m)
}

function dimensions(n,m) {
  if (![n,m,n*m].every(x=>Number.isSafeInteger(x)&&x>0) || n*m > 0xffffffff) {
    throw new RangeError('Dimensions must be positive with an addressable rectangular array')
  }
}

function elementary(n,m) {
  return n<3 || m<3 || !!(n%2 && m%2)
}

let latest
function catalogue(n,m) {
  dimensions(n,m)
  if (latest && latest.n===n && latest.m===m) return latest
  const entries = []
  let chosen=0n,ordered=0n,retained=0,lightest=null
  let compressed=0n,raw=0n,maximum=0n
  const empty=elementary(n,m)
  const {count,total} = empty ? {count:0,total:0n} : roots(n,t=>{
    const span=sizes(t,m).reduce((a,b)=>a+b,0n)
    compressed+=span
    raw+=span*t.weight
    if (span>maximum) maximum=span
    if (!allowed(t,m)) return
    if (n>=5 && t.weight<BigInt(n-1)*BigInt(n)) throw Error('short orbit')
    if (span) entries.push({t,begin:chosen,end:chosen+span})
    chosen+=span
    ordered+=span*t.weight
    retained++
    if (lightest===null || t.weight<lightest) lightest=t.weight
  })
  const info={
    n,m,types:count,retained,ordered:String(ordered),chosen:String(chosen),
    lightest:lightest===null?null:String(lightest),maps:String(total),
    raw:String(raw),compressed:String(compressed),largest:String(maximum)
  }
  if(empty)info.reason='elementary'
  latest={n,m,info,entries,chosen}
  return latest
}

function inventory(n,m) {
  return {...catalogue(n,m).info}
}

// The first p arrows already use b colours in order of first appearance.
// Count anonymous completions by inverting the falling-factorial basis in
// the number of NEW colours. Each unassigned cycle arrow has a different
// target. At each target all unused colours occur with equal frequency.
function suffix(t,m,colors,used,p,b) {
  const {f,cycles}=t
  const fresh=Math.min(m-1-b,f.length-p)
  const left=Array(f.length).fill(0)
  for(let i=p;i<f.length;i++) left[f[i]]++
  const cycleInfo=[]
  for(const cycle of cycles) {
    const seen=new Set(), targets=[]
    for(const i of cycle) {
      if(i<p) seen.add(colors[i])
      else targets.push(f[i])
    }
    if(seen.size>1) continue
    if(!targets.length) return 0n
    const blocked=new Set()
    for(const q of targets) for(const j of used[q]) blocked.add(j)
    cycleInfo.push({targets,mono:seen.size ? +!blocked.has(seen.values().next().value) : null,blocked:blocked.size})
  }
  const exact=[]
  let total=0n
  for(let j=0;j<=fresh;j++) {
    const x=b+j
    let ways=1n
    for(let i=0;i<f.length;i++) {
      const room=x-used[i].size
      if(room<left[i]) {ways=0n;break}
      for(let r=0;r<left[i];r++) ways*=BigInt(room-r)
    }
    if(ways) for(const {targets,mono,blocked} of cycleInfo) {
      let product=1n
      for(const q of targets) product*=BigInt(x-used[q].size)
      const bad=BigInt(mono===null ? x-blocked : mono)
      if(!product || ways%product!==0n) throw Error('inexact cycle count')
      ways=ways/product*(product-bad)
    }
    let factor=1n
    for(let a=0;a<j;a++) {
      ways-=factor*exact[a]
      factor*=BigInt(j-a)
    }
    if(ways<0n || ways%factor!==0n) throw Error('inexact partition count')
    exact.push(ways/factor)
    total+=exact[j]
  }
  return total
}

function index(x) {
  if(typeof x==='bigint' && x>=0n) return x
  if(typeof x==='string' && /^\d+$/.test(x)) return BigInt(x)
  if(Number.isSafeInteger(x) && x>=0) return BigInt(x)
  throw new RangeError('Invalid non-negative range')
}

function enumerateRange(n,m,first,count,visit) {
  if(typeof visit!=='function') throw TypeError('visit must be a function')
  const start=index(first), limit=index(count)
  if(limit>BigInt(Number.MAX_SAFE_INTEGER)) throw RangeError('Range too large for callback count')
  const {entries,chosen}=catalogue(n,m)
  if(start>=chosen || !limit) return 0
  let lo=0,hi=entries.length
  while(lo<hi) {
    const mid=Math.floor((lo+hi)/2)
    if(entries[mid].end<=start) lo=mid+1
    else hi=mid
  }
  let skip=start-entries[lo].begin
  const needed=Number(limit<chosen-start ? limit : chosen-start)
  let emitted=0,stop=false
  for(let j=lo;j<entries.length && emitted<needed && !stop;j++) {
    const {t}=entries[j], {f,cycles}=t
    const colors=Array(n).fill(-1), used=f.map(()=>new Set()), last=new Map()
    for(const c of cycles) last.set(Math.max(...c),c)
    function go(p,b) {
      if(p===n) {
        if(skip) throw Error('Incorrect rank')
        const E=f.map((q,r)=>[0,colors[r]+1,r,q])
        emitted++
        if(visit(E,t.weight)===false)stop=true
        return
      }
      const q=f[p], cycle=last.get(p)
      for(let z=0;z<=b && z<m-1 && emitted<needed && !stop;z++) {
        if(used[q].has(z))continue
        if(cycle && cycle.every(i=>i===p || colors[i]===z))continue
        colors[p]=z
        used[q].add(z)
        const nb=Math.max(b,z+1)
        if(skip) {
          const s=suffix(t,m,colors,used,p+1,nb)
          if(skip>=s) skip-=s
          else go(p+1,nb)
        } else go(p+1,nb)
        used[q].delete(z)
        colors[p]=-1
      }
    }
    go(0,0)
    if(skip)throw Error('Incorrect map count')
  }
  if(!stop && emitted!==needed)throw Error('Incorrect range count')
  return emitted
}

function generate(n,m,visit) {
  const c=catalogue(n,m)
  let offset=0n
  const step=1000000n
  while(offset<c.chosen) {
    let stop=false
    const added=enumerateRange(n,m,offset,step,(E,w)=>{
      if(visit(E,w)===false) {stop=true;return false}
    })
    offset+=BigInt(added)
    if(stop) break
  }
  return {count:c.info.types,total:BigInt(c.info.maps),chosen:c.info.retained}
}
module.exports={inventory,generate,enumerateRange,dimensions,elementary}
