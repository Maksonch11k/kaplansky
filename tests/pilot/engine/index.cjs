'use strict'
// General solver for F2 in a torsion-free group. Node.js >= 18, CommonJS.
const {createHash}=require('node:crypto')
const {inventory,generate,enumerateRange,dimensions,elementary}=require('./roots.cjs')
const {examine}=require('./openings.cjs')
const {reject,certificate}=require('./group.cjs')

function solveRelations(rank,R) {
  if(!Number.isSafeInteger(rank)||rank<2||!Array.isArray(R)||!R.length) {
    throw new RangeError('Expected a nonempty presentation of rank >= 2')
  }
  for(const w of R) {
    if(!Array.isArray(w)||!w.length) throw Error('Empty relation')
    for(let i=0;i<w.length;i++) {
      const x=w[i]
      if(!Number.isSafeInteger(x)||!x||Math.abs(x)>rank||x===-w[(i+1)%w.length]) {
        throw Error('Expected nonempty cyclically reduced words in the compressed alphabet')
      }
    }
  }
  return certificate(rank,R)
}

function hash(n,m,edges,path) {
  return createHash('sha256').update(JSON.stringify([1,n,m,edges,path])).digest('hex')
}

// The cursor indexes the next unvisited node, not the last node already
// counted. Its checksum detects damaged or swapped checkpoints. Replaying
// the path reconstructs only local combinatorial choices, never re-running
// a costly group test or any external memo hook on ancestors.
function slice(n,m,edges,cursor,budget,hooks={}) {
  dimensions(n,m)
  if(!Number.isSafeInteger(budget)||budget<1)throw new RangeError('Invalid test budget')
  if(!Array.isArray(edges)||edges.length>Math.floor(n*m/2)) throw Error('Invalid edge list')
  const stats={tests:0,failed:0,solvable:0,collision:0,byMap:0,byPair:0,dead:0,open:0,
               memoHits:0,memoStores:0,maxDepth:0}
  const samples=[], stack=[], F=[]
  const occupied=new Uint8Array(n*m), degree=new Uint32Array(m)

  function add(i,j,p,q) {
    occupied[n*i+p]=1
    occupied[n*j+q]=1
    degree[i]++
    degree[j]++
    F.push([i,j,p,q])
  }
  for(const e of edges) {
    if(!Array.isArray(e)||e.length!==4||!e.every(Number.isSafeInteger)) throw Error('Invalid pair')
    const [i,j,p,q]=e
    if(i===j||p===q||i<0||j<0||p<0||q<0||i>=m||j>=m||p>=n||q>=n ||
       occupied[n*i+p]||occupied[n*j+q]) throw Error('Invalid or repeated cell')
    add(i,j,p,q)
  }
  function remove() {
    const [i,j,p,q]=F.pop()
    occupied[n*i+p]=0
    occupied[n*j+q]=0
    degree[i]--
    degree[j]--
  }
  function enter(frame) {
    const {u,p,choices,index}=frame
    const slot=choices[index]
    add(u,Math.floor(slot/n),p,slot%n)
  }
  function advance() {
    while(stack.length) {
      const frame=stack[stack.length-1]
      remove()
      frame.index++
      if(frame.index<frame.choices.length) {
        enter(frame)
        return true
      }
      stack.pop()
    }
    return false
  }
  function frame(map,account) {
    const first=occupied.indexOf(0)
    if(first<0)return null
    const u=Math.floor(first/n), p=first%n, choices=[]
    let fresh=false
    for(let v=u+1;v<m;v++) {
      // Unused columns have identical roles. The pivot itself is never
      // offered as its own partner; keep one OTHER unused column.
      if(degree[v]===0) {
        if(fresh)continue
        fresh=true
      }
      if(degree[v]===n)continue
      for(let q=0;q<n;q++) {
        const cell=n*v+q
        if(q===p || occupied[cell])continue
        if(!map.fits(u,v,p,q)) {
          if(account)stats.byPair++
          continue
        }
        choices.push(cell)
      }
    }
    return {u,p,choices,index:0}
  }
  function checkpoint(path) {
    return {v:1,path,hash:hash(n,m,edges,path)}
  }
  function checkedPath(mark) {
    const path=mark.path
    if(mark.v!==1||!Array.isArray(path)||!path.length||
       path.length+edges.length>Math.floor(n*m/2)||
       !path.every(i=>Number.isSafeInteger(i)&&i>=0)||
       mark.hash!==hash(n,m,edges,path)) {
      throw Error('Invalid cursor or wrong root')
    }
    return path
  }
  const stop=hooks.until==null?null:checkedPath(hooks.until)

  // Preorder DFS visits every path before its descendants. Compare actual
  // integer choices only. An equal floating-point position is not a boundary.
  function atStop() {
    const n=Math.min(stack.length,stop.length)
    let i=0
    while(i<n && stack[i].index===stop[i])i++
    if(i===n) {
      if(stack.length===stop.length)return true
      if(stack.length<stop.length)return false
    } else if(stack[i].index<stop[i])return false
    throw Error('Unreachable upper cursor: traversal has passed it')
  }

  // At each level the remaining right siblings are disjoint subtrees whose
  // parent has already passed every group test. They are safe resume points.
  // Position is the left end of the node's equal-child-weight interval.
  function metadata(path) {
    let pos=0, width=1, bounded=!!stop
    const cuts=[]
    for(let d=0;d<stack.length;d++) {
      const k=stack[d].choices.length, i=path[d]
      width/=k
      let last=k-1
      if(bounded) {
        // A proper prefix of stop precedes it. Equality is excluded.
        last=Math.min(last,stop[d]-(d+1===stop.length?1:0))
        if(i<stop[d])bounded=false
      }
      const count=last-i, take=Math.min(24-cuts.length,count)
      // Select shallow levels first. Sample wide levels uniformly. Building
      // in reverse order avoids comparing or sorting rounded positions.
      for(let j=take-1;j>=0;j--) {
        const ordinal=i+1+Math.floor((2*j+1)*count/(2*take))
        const next=path.slice(0,d)
        next.push(ordinal)
        cuts.push({cursor:checkpoint(next),pos:Math.min(1,pos+width*ordinal)})
      }
      pos+=width*i
    }
    return {pos:Math.min(1,pos),cuts:cuts.reverse()}
  }
  function result(done) {
    const next=done?null:checkpoint(stack.map(t=>t.index))
    const out={done,cursor:next,tests:stats.tests,open:stats.open,samples,stats}
    if(!done && hooks.parallel===true)Object.assign(out,metadata(next.path))
    return out
  }

  if(cursor!==null && cursor!==undefined) {
    const path=checkedPath(cursor)
    for(const i of path) {
      const map=examine(n,m,F)
      if(map.excluded)throw Error('Cursor refers to a rejected node')
      const a=frame(map,false)
      if(!a||!Number.isSafeInteger(i)||i<0||i>=a.choices.length)throw Error('Invalid cursor choice')
      a.index=i
      stack.push(a)
      enter(a)
    }
  }
  if(stop && atStop())return result(true)
  if(elementary(n,m)) {
    if(stop)throw Error('Unreachable upper cursor in empty tree')
    return result(true)
  }
  for(;;) {
    ++stats.tests
    stats.maxDepth=Math.max(stats.maxDepth,F.length)
    const map=examine(n,m,F)
    let descend=false
    if(map.excluded)stats.byMap++
    else {
      let active=m
      while(active>1 && !degree[active-1])active--
      if(!reject(n,active,F,stats,hooks)) {
        hooks.onBranch?.(active,F.length)
        const next=frame(map,true)
        if(!next) {
          stats.open++
          const copy=F.map(e=>e.slice())
          if(samples.length<3)samples.push(copy)
          hooks.onOpen?.(copy)
        } else if(!next.choices.length)stats.dead++
        else {
          stack.push(next)
          enter(next)
          descend=true
        }
      }
    }
    if(!descend && !advance()) {
      if(stop)throw Error('Unreachable upper cursor: traversal ended before it')
      return result(true)
    }
    if(stop && atStop())return result(true)
    if(stats.tests>=budget)return result(false)
    if(hooks.continue && (stats.tests===1 || stats.tests%8===0) && !hooks.continue())return result(false)
  }
}

module.exports={inventory,generate,enumerateRange,slice,solveRelations}
