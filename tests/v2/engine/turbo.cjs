'use strict'
// General solver for F2 in a torsion-free group. Node.js >= 18, CommonJS.
const {createHash}=require('node:crypto')
const {inventory,generate,enumerateRange}=require('./plan.cjs')
const {dimensions,elementary}=require('./roots.cjs')
const {solveRelations}=require('./index.cjs')
const {groupTest,native}=require('./backend.cjs')
const {createState}=require('./state.cjs')
const {makeBFS}=require('./bfs.cjs')

function hash(n,m,edges,path) {
  return createHash('sha256').update(JSON.stringify(['turbo2',n,m,edges,path])).digest('hex')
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
  if(n*m>4096||m>512||n>m)throw RangeError('Turbo requires n <= m <= 512 and n*m <= 4096')
  // Only prefer another centre in a search covering ALL initial stars.
  const canonical=hooks.fixed!==true && edges.length===n && edges.every((e,p)=>e?.[0]===0&&e[2]===p)
  const duplicateStart=canonical&&n>8&&hasEarlierStart(edges,n)
  const state=createState(n,m,canonical)
  const {target,degree}=state
  const buf=new Int32Array(n*m*2),slots=[]
  const test=groupTest(n,F,buf,stats,hooks)
  let compared=0
  function add(i,j,p,q) {
    const d=F.length,k=4*d
    buf[k]=i;buf[k+1]=j;buf[k+2]=p;buf[k+3]=q
    state.add(i,j,p,q)
    const e=slots[d]??(slots[d]=[0,0,0,0])
    e[0]=i;e[1]=j;e[2]=p;e[3]=q
    F.push(e)
  }
  for(const e of edges) {
    if(!Array.isArray(e)||e.length!==4||!e.every(Number.isSafeInteger)) throw Error('Invalid pair')
    const [i,j,p,q]=e
    if(i===j||p===q||i<0||j<0||p<0||q<0||i>=m||j>=m||p>=n||q>=n ||
       target[n*i+p]>=0||target[n*j+q]>=0) throw Error('Invalid or repeated cell')
    add(i,j,p,q)
  }
  state.seal()
  // Synchronise the BFS matcher only on nodes surviving the group test.
  const bfs=canonical?makeBFS(n,m,F):null
  compared=F.length
  function canonicalPrefix(){
    if(!bfs)return true
    while(compared<F.length) {
      const e=F[compared++]
      bfs.add(e[0],e[1],e[2],e[3])
    }
    return bfs.passed()
  }
  function remove() {
    const e=F.pop()
    if(bfs&&compared>F.length){
      bfs.remove(e[0],e[1],e[2],e[3]);compared--
    }
    state.remove(e[0],e[1],e[2],e[3])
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
    const first=target.indexOf(-1)
    if(first<0)return null
    const u=Math.floor(first/n), p=first%n, choices=[]
    let fresh=false
    for(let v=u+1;v<m;v++) {
      // Unused columns have identical roles. The pivot itself is never
      // offered as its own partner; keep one OTHER unused column.
      if(degree[v]===0) {
        if(fresh&&canonical)break
        if(fresh)continue
        fresh=true
      }
      if(degree[v]===n)continue
      for(let q=0;q<n;q++) {
        const cell=n*v+q
        if(q===p || target[cell]>=0)continue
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
    return {v:2,path,hash:hash(n,m,edges,path)}
  }
  function checkedPath(mark) {
    const path=mark.path
    if(mark.v!==2||!Array.isArray(path)||!path.length||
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
      const map=state
      if(state.excluded(-1,-1))throw Error('Cursor refers to a rejected node')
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
    const map=state,edge=F.length>edges.length?F[F.length-1]:null
    let descend=false
    if(duplicateStart||(edge?state.excluded(edge[0],edge[1]):state.excluded(-1,-1)))stats.byMap++
    else {
      let active=m
      while(active>1 && !degree[active-1])active--
      if(!test(active)) {
        if(!canonicalPrefix())stats.byMap++
        else {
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

module.exports={inventory,generate,enumerateRange,slice,solveRelations,backend:native?'native':'js'}

// Large catalogues stay streaming. A bounded search for an earlier
// representative can miss a comparison but never remove the minimum.
let lastF,lastPerms
function hasEarlierStart(E,n) {
  if(!lastF||lastF.length!==n||E.some((e,i)=>e[3]!==lastF[i])){
    lastF=E.map(e=>e[3])
    lastPerms=require('./plan.cjs').symmetries(lastF,4096)
  }
  if(lastPerms.length<=1)return false
  const labels=new Int32Array(n+1)
  for(let j=1;j<lastPerms.length;j++){
    const perm=lastPerms[j]
    labels.fill(0)
    let k=0
    for(let i=0;i<n;i++){
      const c=E[perm[i]][1]
      if(!labels[c])labels[c]=++k
      if(labels[c]<E[i][1])return true
      if(labels[c]>E[i][1])break
    }
  }
  return false
}
