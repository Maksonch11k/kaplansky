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
