'use strict'
// Separate construction-path experiment. A move can place ANY disjoint
// pair. The production walk's first-free-cell constraint is not hereditary
// under this deletion rule and must not be mixed into this generator.
const {native}=require('../engine/backend.cjs')
function analyse(n,m,E,mode=0,pivot=-1){
  const count=n+m+2*E.length
  const data=new Int32Array(2*count+n*m)
  if(!native?.iso66)throw Error('Build Turbo 6.6 first')
  if(native.iso66(Int32Array.of(n,m,mode,pivot),Int32Array.from(E.flat()),data)!==count)
    throw Error('Invalid matching')
  const lab=data.subarray(0,count),orbit=data.subarray(count,count*2),cells=data.subarray(count*2)
  const rank=new Int32Array(count)
  for(let i=0;i<count;i++)rank[lab[i]]=i
  const key=E.map(([i,j,p,q])=>{
    const a=(rank[n+i]-n)*n+rank[p],b=(rank[n+j]-n)*n+rank[q]
    return Math.min(a,b)*(n*m)+Math.max(a,b)
  }).sort((a,b)=>a-b).join(',')
  return {lab,orbit,cells,key}
}

// The first canonically labelled occupied cell singles out one pair
// orbit. Either endpoint in this vertex orbit identifies an eligible
// incoming pair, since every occupied cell has a unique mate.
function canonicalLast(n,m,E,info){
  const {lab,orbit}=info
  const target=orbit[lab[n+m]],last=n+m+2*E.length-2
  return target===orbit[last]||target===orbit[last+1]
}
function options(n,m){
  const pairs=[]
  for(let a=0;a<n*m;a++)for(let b=a+1;b<n*m;b++){
    if(a%n!==b%n&&Math.floor(a/n)!==Math.floor(b/n))
      pairs.push({a,b,e:[Math.floor(a/n),Math.floor(b/n),a%n,b%n]})
  }
  return pairs
}
function generate(n,m,maxDepth,visit=()=>{}){
  if(![n,m,maxDepth].every(Number.isSafeInteger)||n<2||n>128||m<2||m>512||
     n*m>16384||maxDepth<0||maxDepth>Math.floor(n*m/2))throw Error('Invalid dimensions or depth')
  const counts=Array(maxDepth+1).fill(0),taken=new Uint8Array(n*m),E=[]
  const moves=options(n,m)
  let attempts=0,rejected=0,siblings=0
  function go(info){
    counts[E.length]++
    visit(E,info)
    if(E.length===maxDepth)return
    // A local set only. No table of diagrams from different parents.
    const seen=new Set()
    for(const {a,b,e} of moves)if(!taken[a]&&!taken[b]){
      attempts++
      E.push(e)
      const child=analyse(n,m,E)
      if(!canonicalLast(n,m,E,child))rejected++
      else if(seen.has(child.key))siblings++
      else{
        seen.add(child.key)
        taken[a]=taken[b]=1
        go(child)
        taken[a]=taken[b]=0
      }
      E.pop()
    }
  }
  go(analyse(n,m,E))
  return {n,m,counts,attempts,rejected,siblings}
}
if(require.main===module){
  const [n=3,m=4,d=Math.floor(n*m/2)]=process.argv.slice(2).map(Number)
  console.log(JSON.stringify(generate(n,m,d)))
}
module.exports={generate,analyse,options}
