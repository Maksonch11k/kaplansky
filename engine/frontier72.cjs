'use strict'
// A root fixes the largest actual intersection of two columns. The
// non-trivial AB paths partition h arrows. All other columns are built
// online, alternating concrete edges with a decision to close the column.
const {createHash}=require('node:crypto')
const {Shifts}=require('./shifts7.cjs')
const {tester}=require('./proof7.cjs')
const {native}=require('./backend.cjs')
function inventory(n,m){
  const lo=Math.ceil(n/(m-1)),hi=n-2,count=Math.max(0,hi-lo+1)
  return {n,m,lo,hi,chosen:String(count),retained:count,types:count,maps:String(count),
          ordered:null,dense67:true,frontier72:true,lazy72:true}
}
function enumerate(n,m,first,count,visit){
  const {retained,hi}=inventory(n,m)
  let k=0
  for(let i=first;i<retained&&i<first+count;i++){
    k++
    if(visit({frontier72:i,h:hi-i})===false)break
  }
  return k
}
function cmp(x,y){
  for(let i=0;i<Math.min(x.length,y.length);i++)if(x[i]!==y[i])return x[i]-y[i]
  return x.length-y.length
}
const PATH=0,SOURCE=1,TARGET=2
let resident=null
function slice(n,m,root,cursor,budget,hooks={}){
  const h=root.h,info=inventory(n,m)
  if(!Number.isSafeInteger(h)||h<info.lo||h>info.hi||root.frontier72!==info.hi-h)
    throw Error('Invalid frontier root')
  if(!Number.isSafeInteger(budget)||budget<1||budget>500000)throw RangeError('Frontier budget 1..500000')
  const total=n*m/2,hash=a=>createHash('sha256').update(JSON.stringify(['columns72',n,m,h,a])).digest('hex')
  const mark=path=>({v:72,path,hash:hash(path)})
  function read(o){
    if(o==null)return null
    if(o.v!==72||!Array.isArray(o.path)||!o.path.length||o.path.length>2*total+n+m||
       !o.path.every(t=>Number.isSafeInteger(t)&&t>=0)||o.hash!==hash(o.path))throw Error('Invalid column cursor')
    return o.path
  }
  const start=read(cursor)
  let stop=read(hooks.until)
  if(start&&stop&&cmp(start,stop)>0)throw Error('Reversed column interval')
  const saved=resident
  resident=null
  if(start&&hooks.resident&&saved&&saved.n===n&&saved.m===m&&saved.h===h&&cmp(start,saved.path)===0)
    return saved.resume(hooks,budget,stop)
  const stats={tests:0,pairTests:0,open:0,maxDepth:0,dead:0,byCycle:0,byShiftClass:0,
    byTreeGroup:0,groupChecks:0,unknownChecks:0,byWindow:0,byRule:0,ruleProofs:0,ruleChecks:0,
    memoHits:0,memoStores:0,learnedRules:0,collision:0,solvable:0,failed:0,byDifference:0,
    closedColumns72:0,byCoreParity:0,byCoreBound:0,byCosets72:0,pathSteps72:0,resumedStack:0,maxColumn72:0,
    checks73:0,byEquations73:0,byForest73:0,byBlocks73:0,cuts73:0,trials73:0,timeouts73:0,partitions73:0}
  const path=[],frames=[],edges=new Int32Array(4*total),mate=new Int32Array(n*m).fill(-1)
  const shifts=new Shifts(n,m,h),quota=new Int32Array(m),links=new Int32Array(m*m)
  const chain=new Int32Array(n),prev=new Int32Array(n),seen=new Int32Array(n)
  const useNative=n<=32&&m<=32&&!!native?.prefix72
  // Only the newly added column is mutable. For a sealed prefix of j
  // columns, n*j-2*k odd cells need partners in the m-j future columns.
  let k=0,j=2,count=0,last=-1,phase=PATH,src=-1,base=0,parts=0,max=h,previous=0
  const exposed=()=>k===h?2:j+1
  let reject=tester(n,m,edges,stats,hooks,exposed),samples=[],preview=[]
  const unpack=d=>Array.from({length:d},(_,i)=>Array.from(edges.subarray(4*i,4*i+4)))
  function allowed(r){
    const c=chain[r],a=prev[c]
    return a<0||seen[c]||seen[a]
  }
  function put(i,b,r,s){
    const x=i*n+r,y=b*n+s
    if(mate[x]>=0||mate[y]>=0||i>=b||r===s)throw Error('Invalid frontier pair')
    edges[k*4]=i;edges[k*4+1]=b;edges[k*4+2]=r;edges[k*4+3]=s
    mate[x]=y;mate[y]=x;links[b*m+i]++;remaining[b]--;remaining[i]--
    return shifts.add(k++,i,b,r,s)
  }
  function pop(){
    const t=4*(--k),i=edges[t],b=edges[t+1]
    mate[i*n+edges[t+2]]=mate[b*n+edges[t+3]]=-1
    links[b*m+i]--;remaining[b]++;remaining[i]++
    shifts.undo(k)
  }
  function frame(d){
    const f=frames[d]??(frames[d]={})
    Object.assign(f,{k,j,count,last,phase,src,base,parts,max,previous})
    if(phase===PATH){
      f.lo=Math.ceil((h-k)/(n-h-parts))
      f.hi=Math.min(h-k,max)
    }else if(phase===SOURCE){
      const U=n*j-2*(k-count),r=m-j
      // d >= ceil(U/r) by choosing a densest next column. Also the
      // following cut U+n-2d must fit into n*(r-1) cells.
      f.need=Math.max(Math.ceil(U/r),Math.ceil((U+n-n*(r-1))/2))
      f.limit=Math.min(n,U,j*h)
      f.lo=count>=f.need?0:last+2
      f.hi=count<f.limit?j*n:0
    }else{f.lo=0;f.hi=n-1}
  }
  function option(f,after=-1){
    let t=Math.max(after+1,f.lo)
    if(t>f.hi)return -1
    if(f.phase===PATH||t===0&&f.phase===SOURCE)return t
    if(f.phase===TARGET){
      for(;t<n;t++)if(t!==src%n&&mate[j*n+t]<0&&allowed(t))return t
      return -1
    }
    outer:for(t=Math.max(t,last+2);t<=f.hi;t++){
      const x=t-1,i=Math.floor(x/n)
      if(mate[x]>=0||!allowed(x%n)||links[j*m+i]>=h)continue
      // Sources are sorted. All earlier choices also meet each of these
      // prefixes, whose maximum incoming counts were already fixed.
      for(let b=i+1;b<j;b++)if(count+1>quota[b]){t=(i+1)*n;continue outer}
      return t
    }
    return -1
  }
  function check(shift,replay,prepared=false){
    if(replay)return !shift
    stats.maxDepth=Math.max(stats.maxDepth,k)
    stats.maxColumn72=Math.max(stats.maxColumn72,exposed())
    if(!prepared&&reject.preview(k))return false
    if(!shift&&useNative){
      const code=native.prefix72(n,m,edges,k,j,h)
      if(code===1){reject.propose(k);stats.byDifference++;return false}
      if(code===2){stats.byCoreParity++;return false}
      if(code===3){stats.byCoreBound++;return false}
      if(code===5){stats.cuts73++;return false}
      if(code===4){stats.byCosets72++;return false}
    }
    return !reject(k,false,shift,true)
  }
  // Split the sealed side at each earlier column boundary. Count the
  // links that each group still owes the complement. The remaining
  // columns must have enough capacity under both the pairwise limit h
  // and every previously chosen maximum. This test is independent of
  // native word limits and does not change any ordinal.
  const remaining=new Int32Array(m).fill(n),report=new Int32Array(8)
  function balanced(){
    const r=m-j-1,odd=n*(j+1)-2*k
    if(odd<0||odd>n*r||(n*r-odd)>h*r*(r-1))return false
    let sum=0
    for(let i=0;i<=j;i++){
      const left=remaining[i]
      if(left>h*r)return false
      sum+=left
      // quota[j] is committed only after this close action is accepted.
      if(i+1<j&&sum>quota[i+1]*r)return false
      if(i+1===j&&sum>count*r)return false
    }
    return true
  }
  function blocks(sealed,depth,mode){
    if(!useNative||!hooks.blocks73||!native.blocks73||sealed>=m)return false
    const code=native.blocks73(n,m,edges,depth,sealed,mode,report)
    if(code<0)return false
    const keys=['checks73','byEquations73','byForest73','byBlocks73','cuts73','trials73','timeouts73','partitions73']
    for(let i=0;i<keys.length;i++)stats[keys[i]]+=report[i]
    return code>0
  }
  function take(d,t,replay){
    const f=frames[d]
    f.next=option(f,t)
    if(phase===PATH){
      if(!replay)stats.pathSteps72++
      const len=t+1
      chain.fill(base,base,base+len)
      prev[base]=previous===len?base-len:-1
      for(let z=1;z<=t;z++)if(!put(0,1,base+z-1,base+z))return false
      parts++;base+=len;previous=len;max=t
      if(k===h){
        for(let i=base;i<n;i++){chain[i]=i;prev[i]=i===base?-1:i-1}
        quota[1]=h;phase=SOURCE
        if(!replay)stats.pairTests+=h
        return check(false,replay)
      }
      return true
    }
    if(phase===SOURCE){
      if(t===0){
        if(!replay)stats.closedColumns72++
        if(!replay&&!balanced()){stats.cuts73++;return false}
        if(useNative&&!replay){
          const code=native.prefix72(n,m,edges,k,j+1,h)
          if(code===2){stats.byCoreParity++;return false}
          if(code===4){stats.byCosets72++;return false}
          if(j+1===Math.ceil(m/2)&&blocks(j+1,k,0))return false
        }
        if(!useNative&&!replay)for(let i=0;i<j;i++)if(links[j*m+i]&&shifts.odd(i,j,mate)){
          stats.byCoreParity++;return false
        }
        quota[j++]=count;count=0;last=-1
      }else{
        src=t-1;seen[chain[src%n]]++;phase=TARGET
      }
      return true
    }
    seen[chain[t]]++
    const i=Math.floor(src/n),r=src%n
    if(!replay)stats.pairTests++
    if(!replay&&hooks.indexed74){
      const p=4*k
      edges[p]=i;edges[p+1]=j;edges[p+2]=r;edges[p+3]=t
      if(reject.preview(k+1))return false
    }
    const shift=!put(i,j,r,t)
    count++;last=src;phase=SOURCE
    return check(shift,replay,hooks.indexed74)
  }
  function undo(d,t){
    const f=frames[d]
    if(f.phase===TARGET)seen[chain[t]]--
    if(f.phase===SOURCE&&t)seen[chain[(t-1)%n]]--
    while(k>f.k)pop()
    ;({j,count,last,phase,src,base,parts,max,previous}=f)
  }
  function result(done){
    if(hooks.summary){hooks.summary.wide=false;hooks.summary.maxFull=m}
    const out={done,cursor:done?null:mark(path.slice()),stats:{...stats},open:stats.open,tests:stats.tests,
      samples,preview,denseKey:'h = '+h}
    if(!done&&hooks.parallel){
      const cuts=[]
      let pos=0,w=1,prefix=0
      while(prefix<path.length&&hooks.previousPath?.[prefix]===path[prefix])prefix++
      prefix=Math.max(0,prefix-1)
      for(let d=0;d<path.length;d++){
        const f=frames[d],width=f.hi-f.lo+1
        w/=width;pos+=w*(path[d]-f.lo)
        const next=d===path.length-1?option(f,path[d]):f.next
        if(next>=0&&cuts.length<8&&w>1e-16){
          const a=path.slice(0,d);a.push(next)
          if(!stop||cmp(a,stop)<0)cuts.push({cursor:mark(a),pos:Math.min(1,pos+w*(next-path[d]))})
        }
      }
      let fraction=0,log=-Infinity
      for(let d=path.length-1;d>=0;d--){
        const f=frames[d],width=f.hi-f.lo+1,t=path[d]-f.lo
        if(t)log=Math.log10(t+fraction)-Math.log10(width)
        else log-=Math.log10(width)
        fraction=(t+fraction)/width
        if(d===prefix)out.local={prefix,fraction,still:0}
      }
      Object.assign(out,{pos:Math.min(1-Number.EPSILON,pos),cuts:cuts.reverse(),logPos:Number.isFinite(log)?log:null})
    }
    if(!done&&hooks.resident)resident={resume,path,n,m,h}
    return out
  }
  function resume(callbacks,limit,boundary){
    hooks=callbacks;budget=limit;stop=boundary
    for(const key of Object.keys(stats))stats[key]=0
    stats.resumedStack=1
    reject=tester(n,m,edges,stats,hooks,exposed)
    samples=[];preview=unpack(Math.min(k,64))
    return walk()
  }
  function walk(){
    // On a costly suffix, attempt one bounded independent proof at
    // a sealed ancestor. Only skip the rest of that exact subtree.
    let skip=-1
    if(useNative&&hooks.blocks73&&path.length>1&&(!stop||cmp(path,stop)<0)){
      let choice=-1,score=Infinity
      for(let d=0;d<path.length-1;d++){
        const f=frames[d],sealed=f.j+1
        if(f.phase!==SOURCE||path[d]!==0||sealed>=m)continue
        const quality=Math.abs(2*sealed-m)
        if(quality<score){choice=d;score=quality}
      }
      if(choice>=0&&blocks(frames[choice].j+1,frames[choice].k,hooks.blocks73)){
        skip=choice
        if(stop&&stop.length>skip&&cmp(path.slice(0,skip+1),stop.slice(0,skip+1))===0)return result(true)
        while(path.length>skip+1){
          const d=path.length-2
          path.pop()
          if(d>skip)undo(d,path[d])
        }
        // The chosen SOURCE action closes a column and adds no edge.
        undo(skip,0)
      }
    }
    for(;;){
      if(stop&&cmp(path,stop)>=0)return result(true)
      if(stats.tests>=budget||hooks.continue&&stats.tests%64===1&&!hooks.continue())return result(false)
      const d=path.length-1,t=path[d]
      stats.tests++
      const blocked=d===skip
      skip=-1
      if(!blocked&&take(d,t,false)){
        if(k>preview.length&&preview.length<64)preview=unpack(Math.min(k,64))
        if(k===total){
          if(j!==m-1||count!==n)throw Error('Incomplete column frontier')
          const E=unpack(total)
          stats.open++
          if(samples.length<3)samples.push(E)
          hooks.onOpen?.(E)
        }else{
          frame(d+1)
          const next=option(frames[d+1])
          if(next>=0){path.push(next);continue}
          stats.dead++
        }
      }
      while(path.length){
        const d=path.length-1
        undo(d,path[d])
        if(frames[d].next>=0){path[d]=frames[d].next;break}
        path.pop()
      }
      if(!path.length)return result(true)
    }
  }
  if(start){
    for(let i=0;i<start.length;i++){
      frame(i)
      const t=start[i]
      if(option(frames[i],t-1)!==t)throw Error('Unreachable column option')
      path.push(t)
      if(i+1<start.length&&!take(i,t,true))throw Error('Unreachable column prefix')
    }
    preview=unpack(Math.min(k,64))
  }else{
    frame(0)
    const t=option(frames[0])
    if(t<0)return result(true)
    path.push(t)
  }
  return walk()
}
module.exports={inventory,enumerate,slice}

