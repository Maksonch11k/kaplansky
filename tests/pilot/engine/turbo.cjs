'use strict'
// General solver for F2 in a torsion-free group. Node.js >= 18, CommonJS.
const {createHash}=require('node:crypto')
const {inventory,generate,enumerateRange}=require('./plan.cjs')
const {dimensions,elementary}=require('./roots.cjs')
const {solveRelations}=require('./index.cjs')
const {groupTest,native}=require('./backend.cjs')
const {createState}=require('./state.cjs')
const {retry}=require('./last.cjs')
const {makeCycles}=require('./cycles.cjs')
const {makeBFS}=require('./bfs.cjs')

function hash(n,m,edges,path) {
  return createHash('sha256').update(JSON.stringify(['turbo3',n,m,edges,path])).digest('hex')
}

// The cursor indexes the next unvisited node, not the last node already
// counted. Its checksum detects damaged or swapped checkpoints. Replaying
// the path reconstructs only local combinatorial choices, never re-running
// a costly group test or any external memo hook on ancestors.
function slice(n,m,edges,cursor,budget,hooks={}) {
  dimensions(n,m)
  if(!Number.isSafeInteger(budget)||budget<1)throw new RangeError('Invalid test budget')
  if(!Array.isArray(edges)||edges.length>Math.floor(n*m/2)) throw Error('Invalid edge list')
  const stats={tests:0,failed:0,solvable:0,collision:0,byMap:0,byPair:0,byRetry:0,dead:0,open:0,
               memoHits:0,memoStores:0,maxDepth:0}
  const samples=[], stack=[], F=[]
  if(n*m>4096||m>512||n>m)throw RangeError('Turbo requires n <= m <= 512 and n*m <= 4096')
  // Only prefer another centre in a search covering ALL initial stars.
  const canonical=hooks.fixed!==true && edges.length===n && edges.every((e,p)=>e?.[0]===0&&e[2]===p)
  const duplicateStart=canonical&&n>8&&hasEarlierStart(edges,n)
  const stop=hooks.until==null?null:checkedPath(hooks.until)
  if(canonical&&!duplicateStart&&!elementary(n,m)&&!hooks.js&&hooks.batch!==false&&
     hooks.walk!==false&&native?.walk&&budget<=500000){
    const path=cursor==null?[]:checkedPath(cursor)
    let width=1
    const used=new Uint8Array(n*m),flat=new Int32Array(n*4)
    for(let i=0;i<n;i++){
      const e=edges[i],j=e[1],q=e[3]
      if(!Array.isArray(e)||e.length!==4||!Number.isSafeInteger(j)||!Number.isSafeInteger(q)||
         j<1||j>=m||j>width||q<0||q>=n||q===i||used[j*n+q])throw Error('Invalid or repeated cell')
      if(j===width)width++
      used[j*n+q]=1
      flat.set(e,4*i)
    }
    const aliases=hooks.aliases!==false
    const flags=+!!(hooks.lookup||hooks.record||hooks.onUnknown)+2*!!hooks.onBranch+
                4*!!hooks.continue+8*aliases
    const limitForBench=0
    const config=Int32Array.of(n,m,budget,flags,limitForBench,path.length,stop?.length||0,...path,...(stop||[]))
    const exchange=new Int32Array(8195), packed=exchange.subarray(3)
    const aux={failed:0,solvable:0,collision:0,memoHits:0,memoStores:0}
    const check=groupTest(n,F,packed,aux,hooks)
    function host(){
      const op=exchange[0],active=exchange[1],d=exchange[2]
      if(op===5)return +!!hooks.continue()
      if(op===3){hooks.onBranch(active,d);return 0}
      if(op===4||op===2){
        F.length=d
        for(let i=0;i<d;i++)F[i]=Array.from(packed.subarray(4*i,4*i+4))
        if(op===4){
          if(retry(n,m,F))return 1
          const copy=F.slice()
          if(samples.length<3)samples.push(copy)
          hooks.onOpen?.(copy)
          return 0
        }
      }
      if(op!==1&&op!==2)throw Error('Invalid native callback')
      aux.failed=aux.solvable=aux.collision=0
      if(!check(active,op===1?packed:null))return 0
      return aux.collision?1:aux.failed?4:2
    }
    const done=native.walk(config,flat,exchange,host)
    if(done===-2)return slice(n,m,edges,cursor,budget,{...hooks,walk:false})
    if(done!==0&&done!==1)throw Error('Invalid native traversal')
    const names=['tests','failed','solvable','collision','byMap','byPair','byRetry','dead','open','memoHits','maxDepth']
    for(let i=0;i<names.length;i++)stats[names[i]]=exchange[i]
    stats.memoHits+=aux.memoHits;stats.memoStores+=aux.memoStores
    if(exchange[13])stats.byAlias=exchange[13]
    if(limitForBench)stats.frontier=exchange[14]
    if(hooks.summary){hooks.summary.maxFull=exchange[11];hooks.summary.wide=!!exchange[12]}
    for(let k=0;k<exchange[15];k++)stack.push({index:exchange[16+2*k],choices:{length:exchange[17+2*k]}})
    return result(!!done)
  }


  const state=createState(n,m,canonical)
  const cycles=n===3&&m>=4?makeCycles(n,m):n===4?require('./cycles4.cjs').makeCycles(n,m):null
  const {target,degree}=state
  const buf=new Int32Array(n*m*2),slots=[]
  const test=groupTest(n,F,buf,stats,hooks)
  const batch=!hooks.js&&native?.siblings&&hooks.batch!==false&&n<=12&&m<=64
  const work=[]
  let skipped=0, compared=0
  // During a rejected sibling the DFS has a logical child but there
  // is no physical mutation to roll back. Positive = rejection, -1/-2
  // = pass, <= -3 = packed relations, 0 = full group test required.
  function add(i,j,p,q) {
    const d=F.length,k=4*d
    buf[k]=i;buf[k+1]=j;buf[k+2]=p;buf[k+3]=q
    state.add(i,j,p,q)
    if(cycles)cycles.add(i,j,p,q)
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
      bfs.remove(e[0],e[1],e[2],e[3])
      compared--
    }
    if(cycles)cycles.remove(e[0],e[1],e[2],e[3])
    state.remove(e[0],e[1],e[2],e[3])
  }
  function enter(frame) {
    const {u,p,choices,index}=frame
    skipped=frame.codes?frame.codes[7+choices.length+index]:0
    if(skipped>0)return
    const slot=choices[index]
    add(u,Math.floor(slot/n),p,slot%n)
  }
  function advance() {
    while(stack.length) {
      const frame=stack[stack.length-1]
      if(skipped<=0)remove()
      skipped=0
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
        if(!map.fits(u,v,p,q)||cycles&&!cycles.fits(u,v,p,q)) {
          if(account)stats.byPair++
          continue
        }
        choices.push(cell)
      }
    }
    const len=choices.length
    let codes=null
    if(batch&&len>=3){
      const b=work[F.length]??(work[F.length]=new Int32Array(7+n*m*2+Math.min(4096,n*m*32)))
      let active=m
      while(active>1 && !degree[active-1])active--
      b[0]=n;b[1]=m;b[2]=active;b[3]=F.length;b[4]=u;b[5]=p;b[6]=len
      b.set(choices,7)
      if(native.siblings(buf,b)===len)codes=b
    }
    return {u,p,choices,index:0,codes}
  }
  function checkpoint(path) {
    return {v:3,path,hash:hash(n,m,edges,path)}
  }
  function checkedPath(mark) {
    const path=mark.path
    if(mark.v!==3||!Array.isArray(path)||!path.length||
       path.length+edges.length>Math.floor(n*m/2)||
       !path.every(i=>Number.isSafeInteger(i)&&i>=0)||
       mark.hash!==hash(n,m,edges,path)) {
      throw Error('Invalid cursor or wrong root')
    }
    return path
  }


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
      if(skipped>0||cycles&&cycles.bad()||state.excluded(-1,-1))throw Error('Cursor refers to a rejected node')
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
    stats.maxDepth=Math.max(stats.maxDepth,F.length+(skipped>0?1:0))
    const map=state,edge=F.length>edges.length?F[F.length-1]:null
    let descend=false
    if(skipped>=8||skipped===-2)stats.memoHits++
    if(skipped>0){
      const reason=skipped&7
      if(reason===1)stats.collision++
      else if(reason===2)stats.solvable++
      else if(reason===4)stats.failed++
      else throw Error('Invalid batch answer')
    }else if(duplicateStart||cycles&&cycles.bad()||(edge?state.excluded(edge[0],edge[1]):state.excluded(-1,-1)))stats.byMap++
    else {
      let active=m
      while(active>1 && !degree[active-1])active--
      const packed=skipped<=-3?stack[stack.length-1].codes.subarray(-3-skipped):null
      if(skipped===-1||skipped===-2||!test(active,packed)) {
        if(!canonicalPrefix())stats.byMap++
        else {
        hooks.onBranch?.(active,F.length)
        if(hooks.summary){
          const full=2*F.length===n*active
          if(full)hooks.summary.maxFull=Math.max(hooks.summary.maxFull,active)
          if(active+(full?1:0)>=m)hooks.summary.wide=false
        }
        const next=frame(map,true)
        if(!next&&retry(n,m,F,hooks.js)){stats.byRetry++}
        else if(!next) {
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
