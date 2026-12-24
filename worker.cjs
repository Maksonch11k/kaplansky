'use strict'
const {native}=require('./engine/backend.cjs')
const {parentPort,workerData}=require('node:worker_threads')
const {isoEnabled,earlierRoot,inventory,enumerateRange,slice}=require('./engine/turbo.cjs')

function plan() {
  let seq, last
  parentPort.on('message',({n,m,first,count,after})=>{
    if(count===0) {
      const t=require('./engine/plan.cjs').counts(n,m)
      if(n<=12){
        const ref=inventory(n,m)
        if(ref.ordered!==t.ordered||ref.chosen!==t.chosen)throw Error('Не совпали два способа подсчёта стартов')
      }
      const total=Number.isSafeInteger(Number(t.chosen))?Number(t.chosen):t.chosen
      return parentPort.postMessage({ordered:t.ordered,total})
    }
    const list=[]
    if(n<=12||require('./engine/plan.cjs').dense(n,m)) {
      const number=enumerateRange(n,m,first,count,E=>{list.push(E)})
      // Preserve indices and edges for root reuse and checkpoint accounting.
      const earlier=n>8&&!require('./engine/plan.cjs').dense(n,m)?list.map(E=>earlierRoot(n,m,E)):undefined
      parentPort.postMessage({list,earlier,after:null,end:number<count})
    } else {
      if(!seq || first!==last)seq=require('./large.cjs').stream(n,m,after)
      let end=false
      for(let j=0;j<count;j++){
        const next=seq.next()
        if(next.done){end=true;break}
        list.push(next.value.edges)
        after=next.value.after
      }
      last=first+list.length
      const earlier=isoEnabled?list.map(E=>earlierRoot(n,m,E)):undefined
      parentPort.postMessage({list,earlier,after,end})
    }
  })
}
// Read existing proofs in short statements, without pinning an old WAL.
// New commits arrive on a separate port, including commits during startup.
// The native trie is shared across workers. An entry can only cause a cut
// after the native checker re-proves it from its own original premises.
function compile74(){
  const {id,n,m,file,archive,hidden}=workerData
  const {DatabaseSync}=require('node:sqlite')
  const {digest}=require('./transfer/verify.cjs')
  const db=new DatabaseSync(file,{readOnly:true})
  db.exec('PRAGMA busy_timeout=5000;PRAGMA query_only=ON')
  const last=db.prepare('SELECT coalesce(max(id),0) AS id FROM facts').get().id
  const range=db.prepare('SELECT key,reason,origin,digest FROM facts WHERE id>? AND id<=? AND kind=1 AND covered IS NULL AND scope IN (0,?)')
  const report={ready:false,records:0,archive:0,paths:0,added:0}
  const batch=new Int32Array(74*2048)
  let used=0
  function send(op,data){
    report.paths=native.index74(op,id,data)
    if(report.paths<0)throw Error('Не удалось построить индекс запретов')
  }
  function flush(){
    if(used)send(5,batch.subarray(0,used))
    used=0
  }
  function add(row){
    if(row[0]&&row[0]!==n)return
    if(used+1+row.length>batch.length)flush()
    batch[used++]=row.length
    batch.set(row,used);used+=row.length
  }
  let cursor=0
  const total=archive?require('./transfer/archive.cjs').attach(native):0
  if(total&&hidden)native.refine(hidden,5,new Int32Array())
  const publish=()=>parentPort.postMessage(report)
  parentPort.on('message',rows=>{
    for(const row of rows)add(row)
    report.added+=rows.length
    flush();publish()
  })
  function step(){
    if(cursor<last){
      const end=Math.min(cursor+4096,last)
      for(const row of range.all(cursor,end,n)){
        if(row.reason!=='pair'||row.key.length>300||digest(row.key,row.reason,row.origin)!==row.digest)continue
        let key
        try{key=JSON.parse(row.key)}catch{continue}
        if(!Array.isArray(key)||key.length<9||key.length>73||key.length%4!==1||
           key.some(x=>!Number.isInteger(x)||x<0||x>36)||native.rule(Int32Array.from(key),2)<0)continue
        ++report.records;add(key)
      }
      flush();cursor=end
    }else if(report.archive<total){
      const end=Math.min(total,report.archive+4096)
      send(6,Int32Array.of(report.archive,end));report.archive=end
    }else{
      db.close()
      report.ready=true;publish();return
    }
    publish()
    setImmediate(step)
  }
  step()
}
function search() {
  const {n,m,ms,origin,signal}=workerData
  const status74=new Int32Array(2)
  const id74=workerData.id74
  if(id74&&native.index74(2,id74,status74)!==1)throw Error('Не удалось подключить индекс запретов')
  let yieldAt
  const dense=require('./engine/plan.cjs').dense(n,m)
  const joint=(n===5&&m===14||n===6&&m===12||n===7&&m===10||n===8&&m===8)&&process.env.KAP_JOINT!=='0'
  // On a queued root, allow one bounded whole-star attempt. A split or a
  // pause request wins over the extension even if its wall limit remains.
  const requestedLimit=Number(process.env.KAP_JOINT_MS)
  const jointLimit=Number.isSafeInteger(requestedLimit)&&requestedLimit>=1&&requestedLimit<=120000?requestedLimit:10000
  // Statistics are local to the worker. Take deltas across slices, including wraparound.
  const training=workerData.learning!==false&&(!dense||process.env.KAP_DENSE_LEARN!=='0')
  const learning65=!dense&&training&&native?.mining65
  let before65=new Int32Array(32),after65=new Int32Array(32)
  let jointUntil=0
  function shouldYield(now){
    if(!signal)return false
    const request=Atomics.load(signal,0)
    // 1 asks for a suffix, 2 asks all workers to pause or stop.
    return request===2||(request===1&&now>=yieldAt)
  }
  if(training&&native?.archive)require('./transfer/archive.cjs').attach(native)
  const reader=training&&workerData.knowledge&&native?.hints?
    new (require('./transfer/knowledge.cjs').Reader)(workerData.knowledge):null
  // workerData otherwise pins every original shared page for the
  // entire lifetime of this worker, even after the View was updated.
  if(workerData.knowledge)workerData.knowledge=null
  const memo=new Map()
  // Unknown is an algorithmic answer for this exact deterministic test.
  // Never use it to eliminate a node. Keep it private and volatile.
  const unknown=new Map()
  let defer=false
  let index
  let queries=0
  // One iterator per FIFO. Repeated keys retain their original place.
  const oldest=memo.keys()
  const unseen=unknown.keys()
  function putMemo(key,value){
    if(memo.size>=workerData.maxMemo&&!memo.has(key))memo.delete(oldest.next().value)
    memo.set(key,value)
  }
  const remember=(key,value)=>{
    if(unknown.size>=12000&&!unknown.has(key))unknown.delete(unseen.next().value)
    unknown.set(key,value)
  }
  function run(task,deadline,budget){
    const saved=[], rules=[], from={}, candidates=[],used=new Map()
    const pending=new Set()
    let earlyHits=0,coldHits=0,subsetHits=0,trialHits=0,sampled=0
    function credit(key,free=0,pair=false){
      let row=used.get(key)
      if(!row){row=[key,0,0,pair];used.set(key,row)}
      ++row[1];row[2]+=Math.max(0,free)
    }
    function note(key,hit,free){
      ++hits
      if(hit[1]!==origin)++cross
      from[hit[1]]=(from[hit[1]]||0)+1
      if(reader)credit(hit[2]||key,free)
      return hit[0]
    }
    function exact(key,rank,R){
      const cached=memo.get(key)
      if(cached||!reader)return cached
      const hit=reader.get(key,rank,R)
      if(hit){++coldHits;putMemo(key,hit)}
      return hit
    }
    let hits=0, cross=0, avoided=0, derived=0, maxFull=0, wide=true
    // A slice may yield to flush a batch, but never drop an eligible
    // proposal because of past hit rates or the pending queue length.
    const hooks={
      fullLearning:training,learning:training,resident:true,blocks73:1,indexed74:!!(training&&id74&&status74[0]),
      onConflict(rule){
        if(!defer)return false
        const n=pending.size
        pending.add(JSON.stringify(rule))
        return pending.size!==n
      },
      onRule:rule=>{rules.push(rule)},
      onTrial(rank,R,us){
        const key=JSON.stringify([rank,R])
        if(key.length<=2048&&!memo.has(key)){
          ++sampled;saved.push([key,'failed',origin,us])
        }
      },
      onCredit(id,count,free){
        const key=reader?.keys[id]
        if(!key)return
        let row=used.get(key)
        if(!row){row=[key,0,0,false];used.set(key,row)}
        row[1]+=count;row[2]+=free;trialHits+=count
      },
      onPull:(t,n)=>reader?.load(t,n)||0,
      onUse:(rule,free)=>{if(reader)credit(JSON.stringify(rule),free,true)},
      early(rank,R,free){
        if(!reader)return
        const key=JSON.stringify([rank,R])
        const hit=exact(key,rank,R)
        if(hit){++earlyHits;return note(key,hit,free)}
      },
      until:task.until,parallel:true,local:true,
      previousPath:task.cursor?.path,section:task.section,
      joint:joint&&!task.cursor&&!task.until,
      jointContinue:()=>performance.now()<jointUntil&&(!signal||Atomics.load(signal,0)===0),
      summary:{maxFull,wide},
      continue:()=>{
        const now=performance.now()
        return now<deadline&&!shouldYield(now)&&candidates.length<24&&pending.size<4096
      },
      onOpen:E=>candidates.push(E),
      lookup(rank,R,free=0){
        const key=JSON.stringify([rank,R])
        let hit=exact(key,rank,R)
        if(!hit && rank<=3){
          if(!index && ++queries===600){
            const items=[]
            for(const [k,[v,s]] of memo){
              const [d,words]=JSON.parse(k)
              if(d<=3 && words.length<=4)items.push([d,words,v,s])
              if(items.length>=3072)break
            }
            index=require('./transfer/index.cjs').createLazyIndex(items)
          }
          if(index){
            let proof
            hit=index.lookupWithSource(rank,R,k=>{proof=k})
            if(hit){derived++;hit.push(proof);putMemo(key,hit)}
          }
        }
        if(!hit&&reader&&rank<=3&&!unknown.has(key)){
          hit=reader.subset(rank,R)
          if(hit){++subsetHits;++derived;putMemo(key,hit)}
        }
        if(hit)return note(key,hit,free)
        if(unknown.has(key)){avoided++;return 'unknown'}
      },
      record(rank,R,result){
        const key=JSON.stringify([rank,R])
        if(key.length>2048)return
        putMemo(key,[result,origin])
        saved.push([key,result,origin])
      },
      onUnknown(rank,R){
        const key=JSON.stringify([rank,R])
        if(key.length<=2048)remember(key,true)
      }
    }
    const out=slice(n,m,task.edges,task.cursor,budget,hooks)
    if(learning65&&hooks.joint){
      native.mining65(after65)
      const names={3:'bankHits65',4:'otherStar65',6:'renamed65',7:'otherRenamed65',8:'learned65',
        14:'proposed65',15:'synthHits65',18:'gapRoots65',19:'gapHits65'}
      for(const [index,name] of Object.entries(names)){
        const d=(after65[index]-before65[index])&0x7fffffff
        if(d)out.stats[name]=d
      }
      const temp=before65
      before65=after65
      after65=temp
    }
    if(reader)Object.assign(out.stats,{earlyHits,coldHits,subsetHits,trialHits,sampled})
    maxFull=hooks.summary.maxFull;wide=hooks.summary.wide
    if(out.open!==candidates.length)throw Error('Missing unresolved pairings')
    return {index:task.index,key:task.key,...out,saved,rules,pending:[...pending],usage:[...used.values()],from,hits,cross,candidates,avoided,derived,maxFull,wide}
  }
  parentPort.on('message',({task,tasks,delta,clauses=[],blocks,lesson,pagesOnly=false,reduce=false,splitSoon=false})=>{
    if(pagesOnly){reader?.view?.extend(blocks);return}
    if(defer!==reduce&&native?.refine){
      defer=reduce
      native.refine(Int32Array.of(+defer),6,new Int32Array())
    }
    if(id74&&native.index74(3,id74,status74)!==1)throw Error('Не удалось обновить индекс запретов')
    reader?.refresh(blocks,lesson)
    if(native?.rule&&training){
      const tree=require('./engine/plan.cjs').hierarchy(n,m)||require('./engine/plan.cjs').frontier(n,m)
      for(const rule of clauses){
        if(tree)require('./engine/proof7.cjs').importRule(rule)
        else native.rule(Int32Array.from(rule),1)
      }
    }
    for(const [key,reason,from] of delta)putMemo(key,[reason,from])
    const start=performance.now()
    yieldAt=start+12
    const deadline=start+(splitSoon?Math.min(ms,32):ms)
    jointUntil=splitSoon?0:start+jointLimit
    if(task)return parentPort.postMessage(run(task,deadline,32768))
    // All tasks keep their own exact cursor and statistics. The unstarted
    // suffix stays in the supervisor's queue, also when the worker dies.
    let budget=splitSoon?4096:65536,stored=0
    const batch=[]
    for(const t of tasks){
      const out=run(t,deadline,budget)
      batch.push(out)
      budget-=out.tests;stored+=out.saved.length
      if(!out.done||out.open||stored>=512||budget<=0||performance.now()>=deadline||shouldYield(performance.now()))break
    }
    parentPort.postMessage({batch})
  })
}
if(workerData.role==='compile74')compile74()
else if(workerData.role==='plan')plan()
else search()
