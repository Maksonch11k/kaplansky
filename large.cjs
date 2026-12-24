'use strict'

// Alternate ordering for large dimensions. No tree, component or map
// catalogue is built. Cursor positions are specific to this ordering.
const {dimensions,elementary}=require('./engine/roots.cjs')

// Keep this test identical to engine/roots.cjs. Only 6 x 10 and its
// transpose use the special open-vertex condition.
function describe(f){
  const a=f.map(()=>0)
  for(const q of f)a[q]++
  let open=0,marked=0
  for(let p=0;p<f.length;p++){
    if(f[f[p]]!==p)open++
    if(f[f[p]]!==p||a[p]!==1)marked++
  }
  return {a,open,marked}
}
function allowed(t,m){
  const n=t.f.length
  const special=n===6&&m===10||n===10&&m===6
  const {open,marked,a}=describe(t.f)
  return (special?open:marked)*m>=3*n&&a.every(d=>d<m)
}

// Vertices 0..r-1 form the cycles. The remaining vertices are in BFS
// order, hence each child is later than its parent. At every vertex,
// the children must already be sorted by their recursive tree codes.
function canonical(f,cycles,r){
  const children=f.map(()=>[]), codes=Array(f.length)
  for(let p=r;p<f.length;p++)children[f[p]].push(p)
  for(let p=f.length-1;p>=0;p--){
    const sub=children[p].map(q=>codes[q])
    for(let i=1;i<sub.length;i++)if(sub[i-1]>sub[i])return false
    codes[p]='('+sub.join('')+')'
  }
  // Rooted tree codes are prefix-free. Concatenation preserves the
  // lexicographic order of tuples. Directed cycles allow rotations only.
  let previous=null, length=0
  for(const cycle of cycles){
    const words=cycle.map(p=>codes[p]), key=words.join('')
    for(let i=1;i<words.length;i++){
      if(words[i]>words[0])continue
      if(words[i]<words[0]||words.slice(i).concat(words.slice(0,i)).join('')<key)return false
    }
    if(length===cycle.length&&previous>key)return false
    length=cycle.length
    previous=key
  }
  return true
}

function* maps(n){
  const f=Array(n), cycles=[]
  function* trees(p,first,r){
    if(p===n){
      if(canonical(f,cycles,r))yield {f,cycles}
      return
    }
    for(let q=first;q<p;q++){
      f[p]=q
      yield* trees(p+1,q,r)
    }
  }
  function* partition(start,min,r){
    if(start===r){
      yield* trees(r,0,r)
      return
    }
    for(let size=min;size<=r-start;size++){
      const left=r-start-size
      if(left&&left<size)continue
      const cycle=Array.from({length:size},(_,i)=>start+i)
      for(let j=0;j<size;j++)f[start+j]=cycle[(j+1)%size]
      cycles.push(cycle)
      yield* partition(start+size,size,r)
      cycles.pop()
    }
  }
  for(let r=2;r<=n;r++)yield* partition(0,2,r)
}

function invalid(){
  throw new RangeError('Unreachable large-search cursor')
}

// Reject malformed or noncanonical maps before a potentially long seek.
// A valid map consists of contiguous increasing cycles with their closing
// edges, followed by the nondecreasing parent list.
function cursor(n,m,after){
  if(after===null)return null
  if(!after||!Array.isArray(after.f)||!Array.isArray(after.colors)||
     after.f.length!==n||after.colors.length!==n)invalid()
  const f=after.f.slice(),colors=after.colors.slice(),cycles=[]
  for(let p=0;p<n;p++){
    if(!Number.isSafeInteger(f[p])||f[p]<0||f[p]>=n||f[p]===p||
       !Number.isSafeInteger(colors[p])||colors[p]<0||colors[p]>=m-1)invalid()
  }
  let r=0,min=2
  while(r<n&&f[r]===r+1){
    const start=r
    while(r<n&&f[r]===r+1)r++
    if(f[r]!==start||r-start+1<min)invalid()
    min=r-start+1
    cycles.push(Array.from({length:min},(_,i)=>start+i))
    r++
  }
  if(!r)invalid()
  for(let p=r;p<n;p++)if(f[p]>=p||(p>r&&f[p]<f[p-1]))invalid()
  if(!canonical(f,cycles,r)||!allowed({f},m))invalid()
  return {f,colors}
}

function* stream(n,m,after=null){
  dimensions(n,m)
  if(elementary(n,m)){
    if(after!==null)invalid()
    return
  }
  let pending=cursor(n,m,after)
  for(const t of maps(n)){
    const {f,cycles}=t
    if(pending&&!f.every((q,i)=>pending.f[i]===q))continue
    if(!allowed(t,m))continue
    const colors=Array(n).fill(-1), used=f.map(()=>new Set()), last=new Map()
    for(const c of cycles)last.set(c[c.length-1],c)

    // Restricted-growth strings canonically name the exterior columns.
    // On the saved map, follow the cursor exactly down to its leaf. Once
    // consumed, normal lexicographic DFS resumes with its next sibling.
    function* paint(p,b){
      if(p===n){
        if(pending){pending=null;return}
        const edges=f.map((q,r)=>[0,colors[r]+1,r,q])
        yield {edges,after:{f:f.slice(),colors:colors.slice()}}
        return
      }
      const q=f[p], cycle=last.get(p)
      for(let z=pending?pending.colors[p]:0;z<=b&&z<m-1;z++){
        if(used[q].has(z)||cycle&&cycle.every(i=>i===p||colors[i]===z)){
          if(pending)invalid()
          continue
        }
        colors[p]=z
        used[q].add(z)
        yield* paint(p+1,Math.max(b,z+1))
        used[q].delete(z)
        colors[p]=-1
      }
      if(pending)invalid()
    }
    yield* paint(0,0)
  }
  if(pending)invalid()
}

module.exports={stream}
