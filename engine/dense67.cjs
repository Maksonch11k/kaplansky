'use strict'
// A planning item fixes three internal multiplicities and the AB row
// paths. Its descendants share fourth/fifth vectors via contiguous ranges.
const {createHash}=require('node:crypto')
const {native,decode}=require('./backend.cjs')
const {retry}=require('./last.cjs')
const sha=x=>createHash('sha256').update(x).digest('hex')
const digest='055f73399dda13a2e45044a1868e17a00eac83e2a50f853c3d233fcc7a0a34ee'
let catalogue
function build(){
  if(catalogue)return catalogue
  if(!native?.dense67)throw Error('Для плотного перебора 10×10 нужен модуль Turbo 7')
  const {body}=require('./cores67.cjs')
  const bytes=require('node:zlib').gunzipSync(Buffer.from(body,'base64'),{maxOutputLength:763110})
  if(bytes.length!==763110||sha(bytes)!==digest)throw Error('Повреждён каталог пятёрок 10×10')
  const raw=bytes.toString('ascii'),groups=new Map(),entries=[]
  for(let i=0;i<raw.length;i+=10){
    const t=raw.slice(i,i+3)
    if(!groups.has(t))groups.set(t,[])
    groups.get(t).push(Number(raw.slice(i+3,i+10)))
  }
  const score=s=>Number(s[0])+Number(s[1])+Number(s[2])
  // Denser triples get scheduled first. Every sorted positive partition
  // of 10 into 10-a parts gives one possible AB set, including singletons.
  for(const key of [...groups.keys()].sort((a,b)=>score(b)-score(a)||Number(b)-Number(a))){
    const codes=Int32Array.from(groups.get(key))
    const part=[]
    function add(left,min){
      const k=10-Number(key[0])-part.length
      if(!k){
        if(left)return
        const seed=[]
        let p=0
        for(const z of part){
          for(let j=1;j<z;j++)seed.push([0,1,p+j-1,p+j])
          p+=z
        }
        entries.push({name:key+'-'+part.join(''),abc:Number(key),codes,seed})
        return
      }
      for(let x=min;x*k<=left;x++){part.push(x);add(left-x,x);part.pop()}
    }
    add(10,1)
  }
  if(groups.size!==67)throw Error('Неверное число троек')
  return catalogue=entries
}
function inventory(){
  const n=build().length
  return {n:10,m:10,chosen:String(n),retained:n,types:67,maps:'76311',ordered:null,
          dense67:true,cores:76311,triples:67}
}
function enumerate(first,limit,visit){
  const entries=build()
  let count=0
  for(let i=first;i<first+limit&&i<entries.length;i++){
    count++
    if(visit({dense67:i,key:entries[i].name})===false)break
  }
  return count
}
function entry(root){
  const j=root?.dense67
  const e=Number.isSafeInteger(j)&&build()[j]
  if(!e||root.key!==e.name)throw Error('Неизвестный старт 6.7')
  return e
}
function validSeed(seed){
  if(!Array.isArray(seed)||seed.length>50||
      !seed.every(e=>Array.isArray(e)&&e.length===4&&e.every(x=>Number.isInteger(x)&&x>=0&&x<10)))
    throw Error('Invalid 10x10 seed')
}
function metadata(cursor,counts,stop,mark){
  const a=cursor.path,cuts=[]
  let pos=0,width=1,bounded=!!stop.length
  for(let d=0;d<a.length;d++){
    const i=a[d],k=counts[d]
    if(!(i>=0&&i<k))throw Error('Invalid dense arity')
    width/=k
    let last=k-1
    if(bounded){
      last=Math.min(last,stop[d]-(d+1===stop.length?1:0))
      if(i<stop[d])bounded=false
    }
    const n=last-i,take=Math.min(n,24-cuts.length)
    for(let j=take-1;j>=0;j--){
      const v=i+1+Math.floor((2*j+1)*n/(2*take))
      cuts.push({cursor:mark([...a.slice(0,d),v]),pos:Math.min(1,pos+width*v)})
    }
    pos+=width*i
  }
  return {pos:Math.min(1,pos),cuts:cuts.reverse()}
}
const names=['tests','open','maxDepth','byDenseGraph','byDifference','byDenseGroup','denseUnknown',
             'denseFour','denseFive','denseTail','dead','densePathCuts','recheckSteps','byRecheck']
const learnt=['ruleChecks','byRule','learnedRules','removedPairs','ruleProofs','portableRules',
  'ruleArchive','denseRecent','denseOffers','denseLong','denseQueued','memoHits','denseSystems',
  'denseLessons','denseExported']
function search(kind,key,abc,codes,seed,cursor,budget,hooks){
  if(!native?.dense67)throw Error('Missing native Turbo 7')
  if(!Number.isSafeInteger(budget)||budget<1||budget>500000)throw RangeError('Dense budget 1..500000')
  const lazy=kind===0&&hooks.deferred===true
  if((lazy||hooks.greedy)&&native.lazy72!==1)throw Error('Для Turbo 7.2 обновите нативный модуль')
  const version=lazy?72:67
  const hash=path=>sha(JSON.stringify(['dense'+version,digest,kind,key,seed,path]))
  const mark=path=>({v:version,path,hash:hash(path)})
  function read(o){
    if(o==null)return []
    if(o.v!==version||!Array.isArray(o.path)||!o.path.length||o.path.length>(lazy?57:52)||
      o.path.some(x=>!Number.isSafeInteger(x)||x<0||x>=76311)||o.hash!==hash(o.path))
      throw Error('Invalid dense cursor or wrong root')
    return o.path
  }
  const start=read(cursor),stop=read(hooks.until)
  // A standalone laboratory slice with no knowledge callbacks stays
  // reproducible. Worker slices explicitly enable training by default.
  const learn=kind!==1&&hooks.learning===true
  if(learn&&native.denseTraining67!==1)throw Error("Для обучения нужен нативный модуль Turbo 7")
  const linked=learn&&!!(hooks.lookup||hooks.record||hooks.early||hooks.onConflict||
                         hooks.onRule||hooks.onPull||hooks.onUse||hooks.onCredit)
  const flags=+!!hooks.continue+2*learn+4*linked+8*!!hooks.lean+16*!!hooks.backlog+32*(hooks.propagate===false)+64*(lazy||hooks.greedy===true)+128*lazy+256*(hooks.free===true)+512*(hooks.blocks73===1)+1024*(hooks.blocks73===2)+2048*(hooks.fullLearning===true)+4096*(hooks.indexed74===true)
  const cfg=Int32Array.of(kind,abc,budget,flags,seed.length,start.length,stop.length,
                           ...seed.flat(),...start,...stop)
  const exchange=new Int32Array(learn?4100:512),samples=[]
  function edges(at,n){
    return Array.from({length:n},(_,i)=>Array.from(exchange.subarray(at+i*4,at+i*4+4)))
  }
  let live=0,retried=0
  const done=native.dense67(cfg,codes,exchange,()=>{
    const op=exchange[0],arg=exchange[1],n=exchange[2]
    if(!op)return +!!hooks.continue()
    if(op!==1){
      if(!linked)throw Error('Incorrect dense callback mode')
      // The buffer is borrowed. Never store a live view as a premise.
      const packed=exchange.subarray(3)
      if(op===9)return hooks.onPull?.(arg,n)||0
      if(op===10){hooks.onUse?.(Array.from(packed.subarray(0,arg)),n);return 0}
      if(op===14)return +!!hooks.onConflict?.(Array.from(packed.subarray(0,arg)))
      if(op===8){hooks.onRule?.(Array.from(packed.subarray(0,arg)));return 0}
      if(op===13){
        for(let i=0;i<arg;i+=3)hooks.onCredit?.(packed[i],packed[i+1],packed[i+2])
        return 0
      }
      if(op===6){hooks.record?.(packed[0],decode(packed),arg===2?'solvable':'failed');return 0}
      if(op===7||op===11){
        const hit=(op===7?hooks.lookup:hooks.early)?.(packed[0],decode(packed),arg)
        return hit==='failed'?4:hit==='solvable'?2:0
      }
      throw Error('Unsupported dense callback')
    }
    if(kind!==1&&n!==50)throw Error('Incomplete candidate')
    const E=edges(3,n)
    ++live
    if(kind!==1&&retry(10,10,E)){++retried;return 1}
    if(samples.length<3)samples.push(E)
    hooks.onOpen?.(E)
    return 1
  })
  if(done!==0&&done!==1)throw Error('Dense walk returned '+done)
  const stats=Object.fromEntries(names.map((s,i)=>[s,exchange[i]]))
  if(stats.open!==live)throw Error('Unbalanced candidate count')
  if(retried){stats.byRetry=retried;stats.open-=retried}
  const path=[],counts=[]
  let at=16
  for(let d=0;d<exchange[14];d++){path.push(exchange[at++]);counts.push(exchange[at++])}
  const out={done:!!done,cursor:done?null:mark(path),tests:stats.tests,open:stats.open,stats,samples,
             preview:edges(at,exchange[15]),denseKey:key}
  if(learn){
    at+=4*exchange[15]
    for(const name of learnt)stats[name]=exchange[at++]
  }
  if(native.hierarchy7){
    const base=16+2*exchange[14]+4*exchange[15]+learnt.length
    ;[stats.byRowGraph,stats.supportProbes,stats.bySupport,stats.supportHits,
      stats.byCoreParity,stats.byTailOrder,stats.byCoreBound,stats.reserved72,stats.byFree72,stats.freeChecks72,stats.byCosets72]=exchange.subarray(base,base+11)
  }
  if(native.blocks73){
    const base=16+2*exchange[14]+4*exchange[15]+learnt.length+11
    ;[stats.checks73,stats.byEquations73,stats.byForest73,stats.byBlocks73,stats.cuts73,stats.trials73,stats.timeouts73,stats.partitions73]=exchange.subarray(base,base+8)
  }
  if(native.index74&&hooks.indexed74){
    const base=16+2*exchange[14]+4*exchange[15]+learnt.length+11+8
    ;[stats.checks74,stats.hits74,stats.last74]=exchange.subarray(base,base+3)
  }
  if(!done&&hooks.parallel){
    Object.assign(out,metadata(out.cursor,counts,stop,mark))
    if(lazy){
      let i=0,fraction=0
      while(i<path.length&&hooks.previousPath?.[i]===path[i])i++
      const prefix=Math.max(0,i-1)
      for(let j=path.length-1;j>=prefix;j--)fraction=(path[j]+fraction)/counts[j]
      out.local={prefix,fraction,still:0}
    }
  }
  if(hooks.summary){hooks.summary.maxFull=10;hooks.summary.wide=false}
  return out
}
function slice(root,cursor,budget,hooks={}){
  const {name,abc,codes,seed}=entry(root)
  return search(0,name,abc,codes,seed,cursor,budget,hooks)
}
// No extremality assumption on fixed, already-labelled inputs. This is
// the unrestricted continuation interface, never a catalogue root.
function fixed(seed,cursor,budget,hooks={}){
  validSeed(seed)
  return search(2,'fixed',0,Int32Array.of(0),seed,cursor,budget,hooks)
}
// Match the earlier 90 five-column benchmark tasks. Disconnected from
// application planning and checkpoint storage. Leaves are partial diagrams.
function fixture(code,seed,cursor,budget,hooks={}){
  validSeed(seed)
  if(typeof code!=='string'||!/^[0-7]{10}$/.test(code))throw Error('Invalid five')
  return search(1,code,Number(code.slice(0,3)),Int32Array.of(Number(code.slice(3))),seed,cursor,budget,hooks)
}
// In 6.7 the first two shape decisions come after the final ABC and
// ABCD edges. Preserve that prefix, but never translate an ordinal inside
// a tail. Revisit the whole last core if its traversal had already started.
function rewind67(root,cursor){
  if(!cursor)return null
  const old=slice(root,cursor,1,{until:cursor})
  if(!old.done||old.tests)throw Error('Failed to validate dense cursor')
  const {name,abc,codes,seed}=entry(root)
  const digits=n=>String(n).split('').reduce((a,b)=>a+Number(b),0)
  const a=cursor.path
  let k=digits(abc)-seed.length
  if(a.length>k){
    const groups=[]
    for(let i=0;i<codes.length;i++)
      if(i===0||Math.floor(codes[i]/10000)!==Math.floor(codes[i-1]/10000))groups.push(i)
    const lo=groups[a[k]]
    k+=1+digits(Math.floor(codes[lo]/10000))
    if(a.length>k)k+=1+digits(codes[lo+a[k]]%10000)
  }
  const path=a.slice(0,k),hash=sha(JSON.stringify(['dense72',digest,0,name,seed,path]))
  const mark={v:72,path,hash}
  const replay=slice(root,mark,1,{until:mark,deferred:true})
  if(!replay.done||replay.tests)throw Error('Failed to replay dense cursor')
  return mark
}
module.exports={inventory,enumerate,slice,fixed,fixture,rewind67}
