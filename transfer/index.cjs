'use strict'
// Only for engine/group.cjs. All surviving generators there are marked
// nonidentity. Arbitrary Nielsen transformations do not preserve these marks.
// For a fixed rank use only signed permutations, cyclic shifts, inversion of
// whole words, and adding relators. See README_RU.md for the implication.
function rotations(s) {
  // Lexicographically least cyclic rotation. Given unequal candidate
  // rotations matching for k letters, the larger and its next k starts lose.
  const n=s.length, d=s+s
  let i=0, j=1, k=0
  while (i<n && j<n && k<n) {
    if (d[i+k]===d[j+k]) {k++;continue}
    if (d[i+k]>d[j+k]) {
      i+=k+1
      if (i===j) i++
    } else {
      j+=k+1
      if (i===j) j++
    }
    k=0
  }
  const pos=Math.min(i,j)
  return d.slice(pos,pos+n)
}
function canonical(w, signed) {
  // One character per signed letter. No hashing or ambiguous separator.
  let a='', b=''
  for (const x of w) {
    const y=signed ? (x>0?signed[x]:-signed[-x]) : x
    a+=String.fromCharCode(75+y)
    b=String.fromCharCode(75-y)+b
  }
  a=rotations(a); b=rotations(b)
  return a<b?a:b
}
function mappings(rank) {
  const out=[]
  function visit(m) {
    if (m.length===rank+1) {out.push(m);return}
    for (let x=1;x<=rank;++x) if (!m.includes(x) && !m.includes(-x)) {
      visit(m.concat(x)); visit(m.concat(-x))
    }
  }
  visit([0])
  return out
}
const maps=new Map([[2,mappings(2)],[3,mappings(3)]])
function eligible(rank,R) {
  return maps.has(rank) && Array.isArray(R) && R.length && R.length<=24 &&
    R.every(w=>Array.isArray(w) && w.length && w.length<=64 &&
      w.every(x=>Number.isSafeInteger(x)&&x!==0&&Math.abs(x)<=rank))
}
// Accept only independently verified positive items, e.g. seed.json entries
// checked by engine.solveRelations. Untrusted file data must not be used here.
function createIndex(items, maxVariants=32768) {
  const buckets=new Map([[2,new Map()],[3,new Map()]])
  const seen=new Set()
  let size=0
  entries: for(const [rank,R,reason,origin='6×10'] of items) {
    if ((reason!=='solvable' && reason!=='failed') || !eligible(rank,R)) continue
    const bucket=buckets.get(rank)
    for (const signed of maps.get(rank)) {
      if (size>=maxVariants)break entries
      const words=[...new Set(R.map(w=>canonical(w,signed)))].sort()
      const key=rank+':'+words.join(',')
      if (seen.has(key))continue
      seen.add(key)
      // Index by a longest relation, to avoid large buckets on short words.
      let anchor=words[0]
      for(const w of words)if(w.length>anchor.length)anchor=w
      let list=bucket.get(anchor)
      if(!list) {list=[];bucket.set(anchor,list)}
      list.push([words.filter(w=>w!==anchor),reason,origin])
      size++
    }
  }
  function lookupWithSource(rank,R) {
    if(!eligible(rank,R))return null
    const bucket=buckets.get(rank)
    const words=R.map(w=>canonical(w))
    for (const w of words) {
      const list=bucket.get(w)
      if (!list)continue
      for (const [tail,reason,origin] of list) {
        if (tail.every(other=>words.includes(other))) return [reason,origin]
      }
    }
    return null
  }
  function lookup(rank,R) {return lookupWithSource(rank,R)?.[0] ?? null}
  return {lookup,lookupWithSource,size}
}
module.exports={createIndex}

// For online workers it is expensive to generate up to 48 signed
// variants of every new proof on the first batch of misses. Index
// necessary invariants and expand only plausible candidates on demand.
// Hashes only select candidates. Success requires a simultaneous signed
// map and exact cyclic comparison on every relation as in createIndex.
function signature(w) {
  let a=0,b=0,c=0,x=0,y=0,z=0,runs=0
  let prev=w[w.length-1]
  for(let i=0;i<w.length;i++){
    const t=w[i],u=Math.abs(t)
    if(u===1){a++;x+=t}
    else if(u===2){b++;y+=t/2}
    else{c++;z+=t/3}
    runs+=+(prev===t)
    prev=t
  }
  a=a*65+Math.abs(x);b=b*65+Math.abs(y);c=c*65+Math.abs(z)
  if(a>b){const v=a;a=b;b=v}
  if(b>c){const v=b;b=c;c=v}
  if(a>b){const v=a;a=b;b=v}
  return ((a*4225+b)*4225+c)*65+runs
}
function createLazyIndex(items,limit=3072){
  const buckets=[null,null,new Map(),new Map()]
  let size=0
  for(const [rank,R,reason,origin='6×10'] of items){
    if(size>=limit)break
    if((reason!=='solvable'&&reason!=='failed')||!eligible(rank,R))continue
    let at=0
    for(let i=1;i<R.length;i++)if(R[i].length>R[at].length)at=i
    const keys=R.map(signature),id=keys[at]
    const b=buckets[rank]
    let list=b.get(id)
    if(!list){list=[];b.set(id,list)}
    list.push({keys,R,at,reason,origin})
    size++
  }
  function lookupWithSource(rank,R,onMatch){
    if(!eligible(rank,R))return null
    const keys=R.map(signature)
    let target
    for(const id of keys){
      const list=buckets[rank].get(id)
      if(!list)continue
      for(const row of list){
        if(!row.keys.every(k=>keys.includes(k)))continue
        if(!target)target=new Set(R.map(w=>canonical(w)))
        for(const perm of maps.get(rank)){
          if(!target.has(canonical(row.R[row.at],perm)))continue
          if(row.R.every((w,j)=>j===row.at||target.has(canonical(w,perm)))){
            if(onMatch)onMatch(JSON.stringify([rank,row.R]))
            return [row.reason,row.origin]
          }
        }
      }
    }
    return null
  }
  return {lookupWithSource,lookup:(d,R)=>lookupWithSource(d,R)?.[0]??null,size}
}
module.exports.createLazyIndex=createLazyIndex

module.exports.canonical=canonical
