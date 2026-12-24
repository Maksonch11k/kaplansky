'use strict'
const {createHash}=require('node:crypto')
const {inventory,enumerate,profile,change,mirrors,duplicateEnd}=require('./profile7.cjs')
const links=require('./links7.cjs')
const {meter}=require('./progress7.cjs')
const {tester}=require('./proof7.cjs')
const {Shifts}=require('./shifts7.cjs')
const compare=(x,y)=>{
  for(let i=0;i<Math.min(x.length,y.length);i++)if(x[i]!==y[i])return x[i]<y[i]?-1:1
  return x.length-y.length
}
// A shift between two distinct labels has infinite order. The arrows
// between two columns, and dually between two rows, cannot close a cycle.
function cyclic(n,mate,i,j,r,s){
  let t=s
  while(t!==r){
    const u=mate[i*n+t]
    if(u<0||Math.floor(u/n)!==j)break
    t=u%n
  }
  if(t===r)return true
  t=j
  while(t!==i){
    const u=mate[t*n+r]
    if(u<0||u%n!==s)break
    t=Math.floor(u/n)
  }
  return t===i
}
// A worker may keep ONE live stack. It is interchangeable with cold
// replay and can disappear at any moment. Never use a hash alone.
let resident=null
function slice(n,m,root,cursor,budget,hooks={}){
  if(!Number.isSafeInteger(budget)||budget<1||budget>500000)throw RangeError('Tree7 budget 1..500000')
  const saved=resident
  resident=null
  if(hooks.resident&&saved&&saved.parallel===!!hooks.parallel&&cursor?.v===71&&cursor.hash===saved.hash&&Array.isArray(cursor.path)&&
     saved.n===n&&saved.m===m&&saved.index===root.tree7&&saved.lo===root.lo&&saved.hi===root.hi&&
     cursor.path.length===saved.path.length&&saved.path.every((v,i)=>v===cursor.path[i]))
    return saved.resume(budget,hooks)
  root={tree7:root.tree7,lo:root.lo,hi:root.hi}
  const stats={resumedStack:0,tests:0,open:0,maxDepth:0,dead:0,profileSteps:0,profileHits:0,blockHits:0,
    learnedBlocks:0,profiles:0,linkSteps:0,linkDead:0,linkMatrices:0,pairTests:0,byCycle:0,byShiftClass:0,byTreeGroup:0,byWindow:0,
    groupChecks:0,unknownChecks:0,skippedLabels:0,byTwin:0,byQuota:0,
    collision:0,solvable:0,failed:0,memoStores:0,
    ruleChecks:0,ruleProofs:0,learnedRules:0,byRule:0,memoHits:0}
  const tree=profile(n,m,root,stats)
  const {rows,cols,steps}=tree
  const hash=path=>createHash('sha256').update(JSON.stringify(['tree71',n,m,root.tree7,path])).digest('hex')
  const mark=path=>({v:71,path,hash:hash(path)})
  const matrices=links.create(rows,cols)
  const total=n*m/2,blocks=steps.length+1,base=blocks+matrices.steps.length
  const progress=hooks.parallel?meter(rows,cols,total):null
  function read(o){
    if(o==null)return null
    if(o.v!==71||!Array.isArray(o.path)||o.path.length<1||o.path.length>base+total||
       !o.path.every((x,d)=>d>=blocks&&d<base?matrices.valid(d-blocks,x):Number.isSafeInteger(x)&&x>=0)||o.hash!==hash(o.path))
      throw Error('Invalid Tree7 cursor')
    return o.path
  }
  let start=read(cursor),stop=read(hooks.until)
  if(start&&stop&&compare(start,stop)>0)throw Error('Reversed Tree7 interval')
  const path=[],frames=[]
  let samples=[]
  // Cut at both roots simultaneously. Category = 2*crossRows+crossCols.
  const quota=new Int32Array(4)
  const top=(axis,x)=>x>=axis.root.right.lo
  const category=(i,j,r,s)=>2*(top(rows,r)!==top(rows,s))+(top(cols,i)!==top(cols,j))
  let mate,edges,pivot,shifts,reject,preview=[],summary
  function allocate(){
    if(mate)return
    mate=new Int32Array(n*m).fill(-1)
    edges=new Int32Array(4*total)
    pivot=new Int32Array(total)
    shifts=new Shifts(n,m)
    reject=tester(n,m,edges,stats,hooks)
  }
  function frame(d){
    if(d<steps.length)frames[d]=tree.frame(d)
    else if(d===steps.length){
      const a=rows.root.cross,b=cols.root.cross
      frames[d]={lo:Math.max(0,a+b-total),hi:Math.min(a,b),start:Math.round(a*b/total)}
    }else if(d>=base){
      const k=d-base
      let p=k?pivot[k-1]+1:0
      while(p<n*m&&mate[p]>=0)p++
      if(p===n*m)throw Error('Missing pivot')
      pivot[k]=p
    }
  }
  function option(d,after=-1){
    if(d>=blocks&&d<base)return after===-1?'':matrices.after(d-blocks,after)
    if(d<blocks){
      const f=frames[d]
      return after+1<=f.hi-f.lo?after+1:-1
    }
    const p=pivot[d-base],i=Math.floor(p/n),r=p%n
    let j=Math.max(i+1,Math.floor((after+1)/n))
    for(;j<m;j++){
      j=links.next(cols,i,j,stats)
      if(j>=m)break
      const end=duplicateEnd(cols,i,j)
      if(end>j){stats.byTwin+=end-j;j=end-1;continue}
      let s=Math.max(0,after+1-j*n)
      while(s<n){
        s=links.next(rows,r,s,stats)
        if(s>=n)break
        if(!quota[category(i,j,r,s)]){
          s=top(rows,s)?n:rows.root.right.lo
          ++stats.byQuota;continue
        }
        const q=j*n+s
        if(mate[q]<0){
          const stop=duplicateEnd(rows,r,s)
          if(stop===s)return q
          stats.byTwin+=stop-s;s=stop;continue
        }
        s++
      }
    }
    return -1
  }
  function take(d,t,replay){
    if(d>=blocks&&d<base){
      if(!replay)stats.linkSteps++
      if(!matrices.apply(d-blocks,t,progress?matrices.steps[d-blocks]:null)){
        if(!replay)stats.linkDead++
        return false
      }
      if(d+1===base){
        for(const a of [rows,cols]){
          links.activate(a)
          mirrors(a,links.exchangeable)
        }
        if(!replay)stats.linkMatrices++
        preview=[]
        summary={...summary,rowLinks:links.four(rows),columnLinks:links.four(cols)}
        allocate()
      }
      return true
    }
    if(d<blocks){
      if(!replay)stats.profileSteps++
      if(d<steps.length)return tree.take(d,frames[d],t)
      const f=frames[d],both=f.lo+(f.start-f.lo+t)%(f.hi-f.lo+1)
      const a=rows.root.cross,b=cols.root.cross
      quota[0]=total-a-b+both;quota[1]=b-both;quota[2]=a-both;quota[3]=both
      if(!replay)stats.profiles++
      matrices.start()
      summary={rowMass:rows.root.left.e,columnMass:cols.root.left.e,rowCut:a,columnCut:b,both}
      return true
    }
    const k=d-base,p=pivot[k],q=t
    const i=Math.floor(p/n),r=p%n,j=Math.floor(q/n),s=q%n
    if(progress)progress.pair(k,i,j,r,s)
    const cycle=cyclic(n,mate,i,j,r,s)
    mate[p]=q;mate[q]=p
    edges[4*k]=i;edges[4*k+1]=j;edges[4*k+2]=r;edges[4*k+3]=s
    links.change(cols,i,j,-1);links.change(rows,r,s,-1)
    change(cols,i,j,-1);change(rows,r,s,-1);quota[category(i,j,r,s)]--
    const shift=!shifts.add(k,i,j,r,s)
    if(replay)return !cycle&&!shift
    stats.pairTests++
    stats.maxDepth=Math.max(stats.maxDepth,k+1)
    if(reject(k+1,cycle,shift))return false
    if(k<64&&k>=preview.length)preview=unpack(k+1)
    return true
  }
  function undo(d){
    if(d<base)return
    const k=d-base,p=pivot[k],at=4*k
    shifts.undo(k)
    mate[mate[p]]=-1;mate[p]=-1
    const i=edges[at],j=edges[at+1],r=edges[at+2],s=edges[at+3]
    links.change(cols,i,j,1);links.change(rows,r,s,1)
    change(cols,i,j,1);change(rows,r,s,1);quota[category(i,j,r,s)]++
  }
  function unpack(count){
    return Array.from({length:count},(_,i)=>Array.from(edges.subarray(4*i,4*i+4)))
  }
  function leaf(){
    if(quota.some(x=>x)||[cols,rows].some(a=>a.available.some(Boolean)||a.nodes.some(x=>x.exit||x.cross||x.need)))
      throw Error('Invalid final profile')
    // Unresolved full matchings are open candidates. No claim that the
    // raw equations admit distinct labels in a torsion-free group.
    const all=unpack(total)
    stats.open++
    if(samples.length<3)samples.push(all)
    hooks.onOpen?.(all)
  }
  function result(done){
    if(hooks.summary){hooks.summary.wide=false;hooks.summary.maxFull=m}
    const out={done,cursor:done?null:mark(path.slice()),stats:{...stats},tests:stats.tests,open:stats.open,
      samples,preview,denseKey:(root.lo===root.hi?String(root.lo):root.lo+'–'+root.hi),
      treeProfile:summary}
    if(!done&&hooks.parallel){
      const cuts=[]
      let pos=0,w=1
      for(let d=0;d<Math.min(blocks,path.length)&&w>1e-14;d++){
        const count=frames[d].hi-frames[d].lo+1
        w/=count
        const after=path[d]+1
        if(after<count&&cuts.length<8){
          const p=[...path.slice(0,d),after]
          if(!stop||compare(p,stop)<0)cuts.push({cursor:mark(p),pos:Math.min(1,pos+w*after)})
        }
        pos+=w*path[d]
      }
      out.cuts=cuts.reverse()
      // Cuts still use the original exact profile boundaries. The meter
      // also reads the unvisited final digit, without taking it.
      const last=path.length-1
      if(last>=base){
        const p=pivot[last-base],q=path[last]
        progress.pair(last-base,Math.floor(p/n),Math.floor(q/n),p%n,q%n)
      }else if(last>=blocks){
        const i=last-blocks,step=matrices.steps[i]
        step.logWidth=0;step.logOffset=-Infinity
        if(path[last])matrices.measure(i,path[last],step)
      }
      Object.assign(out,progress.report(path,blocks,base,frames,matrices.steps,hooks.previousPath,hooks.section))
    }
    if(!done&&hooks.resident){
      resident={n,m,parallel:!!hooks.parallel,index:root.tree7,lo:root.lo,hi:root.hi,path,hash:out.cursor.hash,resume}
      // Drop callbacks that close over the previous worker message.
      hooks=reject=cursor=start=stop=null
      samples=[];preview=[]
    }
    return out
  }
  function resume(limit,callbacks){
    hooks=callbacks;budget=limit
    stop=read(hooks.until)
    if(stop&&compare(path,stop)>0)throw Error('Reversed Tree7 interval')
    for(const key of Object.keys(stats))stats[key]=0
    stats.resumedStack=1
    if(edges)reject=tester(n,m,edges,stats,hooks)
    const k=path.length-1-base
    if(k>0)preview=unpack(Math.min(64,k))
    if(path.length<=blocks)summary=undefined
    return walk()
  }
  if(start){
    for(let d=0;d<start.length;d++){
      const t=start[d]
      frame(d)
      if(d>=blocks&&d<base){
        if(t&&d+1===start.length&&!matrices.apply(d-blocks,t))throw Error('Invalid link distribution')
      }else if(option(d,t-1)!==t)throw Error('Unreachable Tree7 option')
      path.push(t)
      if(d+1<start.length&&!take(d,t,true))throw Error('Unreachable Tree7 prefix')
    }
    const k=path.length-1-base
    if(k>0)preview=unpack(Math.min(64,k))
  }else{
    frame(0)
    if(option(0)<0)return result(true)
    path.push(0)
  }
  // Reconstruct a 7.1.0 display coordinate without visiting the pending
  // option. This is used once for previously started, now waiting pieces.
  if(start&&hooks.positionOnly)return result(false)
  return walk()
  function walk(){
    // The stack always ends at the next unvisited decision. Both the
    // structural and concrete stages use monotonically increasing ordinals.
    for(;;){
      if(stop&&compare(path,stop)>=0)return result(true)
      if(stats.tests>=budget||hooks.continue&&stats.tests>0&&(stats.tests%64===1)&&!hooks.continue())
        return result(false)
      const d=path.length-1
      stats.tests++
      if(take(d,path[d],false)){
        if(path.length===base+total)leaf()
        else{
          frame(d+1)
          const child=option(d+1)
          if(child!==-1){path.push(child);continue}
          stats.dead++
        }
      }
      for(;;){
        const depth=path.length-1
        undo(depth)
        const candidate=option(depth,path[depth])
        if(candidate!==-1){path[depth]=candidate;break}
        path.pop()
        if(!path.length)return result(true)
      }
    }
  }
}
module.exports={inventory,enumerate,slice,cyclic}
