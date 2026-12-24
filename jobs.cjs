'use strict'
const os=require('node:os')
const path=require('node:path')
const {randomUUID}=require('node:crypto')
const {Worker}=require('node:worker_threads')
const {version,maxMemo,maxRules}=require('./store.cjs')
const {counts:countStarts,dense,hierarchy,frontier,lazyDense}=require('./engine/plan.cjs')

const parts=require('./parts.cjs')
const resources=typeof process!=='undefined'&&process.versions?.node?require('./resources.cjs'):null
const cpu=os.availableParallelism()
const limits={maxWorkers:Math.min(64,cpu),defaultWorkers:Math.min(4,Math.max(1,cpu-2)),maxSide:1000,maxCells:1000000}
const stamp=()=>new Date().toISOString()
const source=(n,m)=>Math.min(n,m)+'×'+Math.max(n,m)
const done=r=>r.status==='excluded'||r.status==='open'
const swap=(edges,transpose)=>!edges||!transpose?edges:edges.map(([i,j,p,q])=>[p,q,i,j])
function bad(s,code=400){const e=Error(s);e.httpCode=code;throw e}
function validate(n,m,w=1){
  if(![n,m].every(i=>Number.isSafeInteger(i)&&i>0&&i<=limits.maxSide)||n*m>limits.maxCells)
    bad('Нужны целые стороны от 1 до '+limits.maxSide+' и не более '+limits.maxCells+' клеток.')
  if(!Number.isSafeInteger(w)||w<1||w>limits.maxWorkers)bad('Число потоков должно быть от 1 до '+limits.maxWorkers+'.')
}
// A computer-assisted bound on the two supports, see proofs/SUPPORT_RU.md.
// Keep the low-level enumeration API independent of this direct answer.
const directBounds=!(typeof process!=='undefined'&&process.env?.KAP_ENUMERATE==='1')
function elementary(n,m,fresh=true){
  if(n%2&&m%2)return 'Нечётное число клеток. В характеристике 2 полное спаривание невозможно.'
  if(n===1)return 'Один элемент носителя обратим, поэтому произведение ненулевое.'
  if(n===2)return 'Два элемента потребовали бы конечной орбиты нетривиального сдвига в группе без кручения.'
  if(directBounds){
    const lower=Math.max(16-n,n===3?19:n===4?14:3)
    if(m<lower)return 'По теореме 1.4 Нильсена и Сёльберг при '+n+' строках требуется хотя бы '+lower+' столбцов. Перебор не потребовался.'
    // No shortened work is credited to a restored cursor. v4 and the
    // cycle enumerator remain available for independent computations.
    if(fresh&&((n===3&&m<=36)||(n===4&&m<=15)||(n===5&&m===12))){
      const proof=n===5?'proofs/FIVE12_RU.md':'proofs/SUPPORT64_RU.md'
      return 'Вычислительная проверка Turbo 6.4 исключает '+n+'×'+m+' в F₂[G] для групп без кручения. Использован готовый результат из '+proof+'. Новый обход не выполнялся.'
    }
  }
  return null
}
const counts=new Map()
function estimate(a,b){
  validate(a,b)
  const n=Math.min(a,b),m=Math.max(a,b),reason=elementary(n,m),transposed=a>b
  if(reason)return {ordered:'0',total:0,transposed,reason}
  const key=source(n,m)
  if(dense(n,m)){
    const info=countStarts(n,m)
    if(info.frontier72)return {dense67:true,lazy72:true,frontier72:true,lo:info.lo,hi:info.hi,ordered:null,total:Number(info.chosen),transposed,reason:null}
    if(info.tree7)return {dense67:true,tree7:true,links71:true,lo:info.lo,hi:info.hi,ordered:null,total:Number(info.chosen),transposed,reason:null}
    return {dense67:true,lazy72:lazyDense(n,m),cores:info.cores,triples:info.triples,ordered:null,total:Number(info.chosen),transposed,reason:null}
  }
  if(!counts.has(key)){
    const {ordered,chosen}=countStarts(n,m)
    counts.set(key,{ordered,total:Number.isSafeInteger(Number(chosen))?Number(chosen):chosen})
  }
  return {...counts.get(key),reason:null,transposed}
}
let calculating
async function webEstimate(a,b){
  validate(a,b)
  const n=Math.min(a,b),m=Math.max(a,b),key=source(n,m)
  if(dense(n,m)||(n<=32&&n!==8)||elementary(n,m)||counts.has(key))return estimate(a,b)
  // Heavy previews never block a pause or the receipt of a worker result.
  if(calculating){
    await calculating
    return webEstimate(a,b)
  }
  calculating=new Promise((resolve,reject)=>{
    const w=new Worker(workerFile,{workerData:{role:'plan'}})
    w.once('message',x=>{counts.set(key,x);w.terminate();resolve()})
    w.once('error',reject)
    w.postMessage({n,m,count:0})
  }).finally(()=>{calculating=null})
  await calculating
  return estimate(a,b)
}
function carries(N,M,n,m){
  return N%n===0&&M%m===0 || N%m===0&&M%n===0
}
const workerFile=path.join(__dirname,'worker.cjs')
class Jobs{
  constructor(store,{ms=240,minWorkers=0,archive=true}={}){
    this.store=store
    this.archive74=archive
    this.ms=ms
    this.runs=store.load()
    this.active=null
    this.failed=null
    this.closing=false
    this.retiring=new Set()
    if(store.bank){
      // Drop obsolete worker references, including in workers with no
      // queued searches. Coalesce releases in a single coordinator turn.
      store.bank.ram.onRelease=()=>{
        if(this.releaseTask||this.closing)return
        this.releaseTask=setImmediate(()=>{
          this.releaseTask=null
          if(this.closing)return
          this.reduction?.releasePages()
          if(!this.active)return
          for(const w of this.active.pool){
            if(w.task!==null)continue
            const blocks=this.pageDelta(w)
            if(blocks)w.worker.postMessage({pagesOnly:true,blocks})
          }
        })
      }
      const {Maintenance}=require('./transfer/maintenance.cjs')
      this.reduction=new Maintenance(store,{workers:minWorkers,archive,searching:()=>this.active?.r.status==='running',onUpdate:rows=>{
        if(this.active)for(const r of rows)this.store.accept(r.key,r.reason,r.origin)
      }})
    }
    let restart
    for(const r of this.runs.values()){
      if(r.version===version)parts.prepare(r)
      if(['running','preparing'].includes(r.status)){
        if(restart)throw Error('Конфликт сохранённых очередей')
        restart=r
      }else if(['pausing','stopping'].includes(r.status)){
        r.status=r.status==='pausing'?'paused':'stopped'
        store.save(r)
      }
    }
    if(restart){
      restart.workers=Math.min(limits.maxWorkers,restart.workers)
      this.activate(restart)
    }
  }
  elapsed(r){
    const a=this.active
    return r.elapsed+((a?.r===r)?(performance.now()-a.tick)/1000:0)
  }
  view(r,detail){
    if(!r)return null
    const a=this.active?.r===r?this.active:null
    const {tasks,after,version:v,reuse,preview,samples,groups,...fields}=r
    const elapsed=this.elapsed(r)
    const transposed=r.n>r.m
    return {...fields,...(detail?parts.tracks(r,a):{}),
      ...(detail&&r.lazy72?{workingRoots:(a?.pool||[]).filter(w=>w.task!==null).map(w=>w.root+1).sort((a,b)=>a-b)}:{}),total:r.total??r.plannedTotal??null,elapsed,rate:elapsed>(r.import72?.elapsed||0)?(r.tests-(r.import72?.tests||0))/(elapsed-(r.import72?.elapsed||0)):0,busy:a?a.pool.filter(w=>w.task!==null).length:0,
      transposed,preview:detail?swap(preview,transposed):[],samples:detail?samples.map(s=>swap(s,transposed)):[],
      reuse:{...reuse,rules:this.store.bank?.stats.pairs||this.store.rules?.size||0,seed:this.store.seed,size:this.store.bank?.stats.systems||this.store.memo.size,
        from:Object.entries(reuse.from).map(([source,count])=>({source,count})).sort((x,y)=>y.count-x.count)}}
  }
  // A published position must survive an immediate process kill.
  checkpoint(){
    if(!this.active?.buffer)return
    try{this.commit()}catch(e){this.fail(e)}
  }
  state(id) {
    this.checkpoint()
    // Two direct results can finish in the same millisecond. Break a
    // timestamp tie by showing the more recently created run first.
    const list=[...this.runs.values()].reverse().sort((x,y)=>y.updatedAt.localeCompare(x.updatedAt))
    if(id&&!this.runs.has(id))bad('Запуск не найден',404)
    const current=id?this.runs.get(id):this.active?.r??list[0]
    return {limits,index74:this.active?.index74,wal:this.store.wal?.info(),reduction:this.reduction?.info(),knowledge:this.store.bank?.info(),activeId:this.active?.r.id??null,run:this.view(current,true),
      runs:list.map(r=>this.view(r,false)),warning:this.failed||this.store.copyWarning}
  }
  start({n,m,workers=limits.defaultWorkers,minWorkers}) {
    validate(n,m,workers)
    if(this.failed||this.closing)bad('Сервер остановлен для проверки состояния',503)
    const target=source(n,m)
    const prev=[...this.runs.values()].find(r=>r.version===version && source(r.n,r.m)===target)
    if(this.active){
      if(this.active.r===prev && n===prev.n)return {id:prev.id,reused:'Этот перебор уже запущен.'}
      bad('Сначала поставьте текущий запуск на паузу.',409)
    }
    if(minWorkers!==undefined)this.reduction?.configure(minWorkers)
    if(prev){
      prev.n=n;prev.m=m;prev.updatedAt=stamp()
      if(done(prev)){
        this.store.save(prev)
        return {id:prev.id,reused:'Загружен готовый результат. Повторный обход не потребовался.'}
      }
      prev.workers=workers
      this.activate(prev)
      return {id:prev.id,reused:'Продолжен сохранённый обход.'}
    }
    const now=stamp()
    const r={id:randomUUID(),n,m,workers,version,...(frontier(n,m)?{dense67:true,lazy72:true,frontier72:true}:lazyDense(n,m)?{dense67:true,lazy72:true}:hierarchy(n,m)?{dense67:true,tree7:true,links71:true}:dense(n,m)?{dense67:true}:{}),createdAt:now,updatedAt:now,status:'preparing',
      elapsed:0,total:null,ordered:null,generated:0,done:0,tests:0,open:0,reason:null,
      preview:[],samples:[],tasks:[],after:null,stats:{},fullWidth:0,reuse:{roots:0,rootSources:{},divisor:null,hits:0,cross:0,saved:0,from:{},avoided:0,derived:0}}
    this.runs.set(r.id,r)
    this.activate(r,true)
    return {id:r.id}
  }
  command(op,{id,workers,minWorkers}){
    if(op==='reduce'&&this.reduction){
      this.reduction.configure(minWorkers)
      return {id}
    }
    const r=this.runs.get(id)
    if(!r)bad('Запуск не найден',404)
    if(op==='resume'){
      if(!['paused','stopped','error'].includes(r.status))bad('Нельзя продолжить этот запуск.',409)
      return this.start({n:r.n,m:r.m,workers:workers??r.workers,minWorkers})
    }
    if(this.active?.r!==r || !['preparing','running'].includes(r.status))bad('Этот запуск сейчас не выполняется.',409)
    r.status=op==='pause'?'pausing':'stopping'
    this.signal(2)
    try{
      this.commit()
      this.pump()
    }catch(e){this.fail(e);throw e}
    return {id}
  }
  activate(r,fresh=false){
    const n=Math.min(r.n,r.m),m=Math.max(r.n,r.m)
    const a=this.active={r,n,m,tick:performance.now(),pool:[],retired:new WeakSet(),planner:null,planning:false}
    // A busy worker cannot receive a message from the event loop until
    // slice() returns. Its existing cooperative deadline hook can read
    // this flag during the walk. Offline pages can lack SharedArrayBuffer.
    if(resources)a.signal=new Int32Array(new SharedArrayBuffer(4))
    r.status='preparing'
    r.reason=null
    this.store.compact()
    parts.prepare(r)
    try{
      this.commit()
      const reason=elementary(n,m,fresh)
      if(reason){
        r.total=0;r.ordered='0';r.reason=reason
        return this.finish()
      }
      // A complete exclusion transfers to simultaneous divisors by multiplying
      // both factors by independent central sums in the torsion-free G x Z.
      // No previous search counts are credited to this run.
      for(const old of this.runs.values()){
        if(old===r||old.version!==version||old.status!=='excluded')continue
        const src=source(old.n,old.m)
        if(r.generated===0 && carries(old.n,old.m,n,m)){
          r.total=0;r.ordered=null;r.reuse.divisor=src
          r.reason='Следствие результата '+src+' по делимости обоих носителей. Дополнительный обход не потребовался.'
          return this.finish()
        }
        // Every allowed smaller root embeds in the larger catalogue. A
        // derived result is never used as a new independent root proof.
        const s=Math.min(old.n,old.m), width=Math.max(old.n,old.m)
        const target=s===n?m:s===m?n:0
        if(!r.dense67 && !old.dense67 && r.generated===0 && target>=3 && target<width && old.fullWidth<target &&
           s!==width && old.tests>0 && old.reuse.roots===0 && !old.reuse.width && !(s===6 && width===10)){
          const t=estimate(n,m)
          r.total=Number.isSafeInteger(t.total)?t.total:0;r.ordered=t.ordered
          r.done=r.generated=r.reuse.roots=r.total
          r.reuse.width=src
          r.reuse.rootSources[src]=r.total
          r.reason='Весь размер исключён по полному обходу '+src+'. Проверена применимость всех его стартов к меньшей ширине.'
          return this.finish()
        }
      }
      if(resources){
        a.requestedWorkers=r.workers
        a.growAt=performance.now()+4000
        const admitted=resources.admit(r.workers)
        r.memoryNote=null
        if(!admitted){
          r.status='pausing'
          r.reason='Мало свободной оперативной памяти. Очередь сохранена на паузе.'
          return this.finish()
        }
        if(admitted<r.workers)r.memoryNote='По доступной памяти запущено '+admitted+' из '+r.workers+' воркеров.'
        r.workers=admitted
        a.memoryTick=performance.now()+1000
      }
      if(r.dense67&&this.store.bank&&typeof process!=='undefined'&&process.versions?.node&&process.env.KAP_DENSE_LEARN!=='0'){
        const {native}=require('./engine/backend.cjs')
        if(native?.index74){
          a.id74=native.index74(0,0,Int32Array.of(n,m))
          if(a.id74<=0)throw Error('Ошибка создания индекса запретов')
          a.index74={paths:0,ready:false,records:0,archive:0,added:0}
          a.compiler=this.launch({role:'compile74',id:a.id74,n,m,archive:this.archive74,
            hidden:this.store.bank.archiveHidden,file:this.store.bank.file},info=>{a.index74=info})
          this.store.add74=rule=>{
            if(!a.send74){
              a.send74=[]
              a.publish74=setImmediate(()=>{
                const rows=a.send74
                a.send74=null
                if(this.active===a)a.compiler.postMessage(rows)
              })
            }
            a.send74.push(rule)
          }
        }
      }
      a.planner=this.launch({role:'plan'},msg=>this.planned(msg))
      if(r.total===null && !r.plannedTotal){
        a.planning=true
        const cached=counts.get(source(n,m))
        if(cached&&n>12)this.planned(cached)
        else a.planner.postMessage({n,m,count:0})
      }else{
        r.status='running'
        this.pump()
      }
    }catch(e){this.fail(e);throw e}
  }
  launch(data,receive){
    const a=this.active
    const w=new Worker(workerFile,{workerData:data})
    w.on('message',x=>{
      if(this.active!==a||a.retired.has(w))return
      try{receive(x)}catch(e){this.fail(e)}
    })
    w.on('error',e=>{if(this.active===a&&!a.retired.has(w))this.fail(e)})
    w.on('exit',code=>{if(this.active===a&&!a.retired.has(w))this.fail(Error('Прерван вычислительный поток ('+code+')'))})
    return w
  }
  planned({ordered,total,list,earlier,after,end}){
    const a=this.active,{r}=a
    let compared=0
    a.planning=false
    if(ordered!==undefined){
      if((a.n<=12||r.dense67) && !Number.isSafeInteger(total))throw Error('Недопустимый размер очереди')
      r.ordered=ordered
      counts.set(source(a.n,a.m),{ordered,total})
      if(a.n<=12||r.dense67)r.total=total
      else r.plannedTotal=total
      parts.makeGroups(r)
      if(r.status==='preparing')r.status='running'
    }else{
      if(earlier&&(!Array.isArray(earlier)||earlier.length!==list.length))throw Error("Invalid root comparisons")
      const base=r.generated
      for(const edges of list){
        const index=r.generated++
        const hit=r.dense67?null:this.store.matchRoot(a.n,a.m,edges)
        if(hit){
          parts.reused(r,index,hit)
          r.done++
          r.reuse.roots++
          r.reuse.rootSources[hit]=(r.reuse.rootSources[hit]||0)+1
          r.preview=edges
        }else{
          const task=parts.initTask({index,edges,cursor:null,open:0,maxFull:0,independent:true,wide:true})
          r.tasks.push(task)
          if(earlier?.[index-base]===true){
            // Exact one-node byStart closure. As in receive(), apply()
            // accounts for the group and marks this proof non-transferable.
            if(a.n<=8)throw Error('Unexpected root comparison')
            compared++
            const stats={tests:1,failed:0,solvable:0,collision:0,byMap:1,byPair:0,byRetry:0,
              dead:0,open:0,memoHits:0,memoStores:0,maxDepth:a.n,byStart:1,
              earlyHits:0,coldHits:0,subsetHits:0,trialHits:0,sampled:0}
            if(this.apply({task,piece:task.parts[0]},{index,key:0,done:true,cursor:null,
                tests:1,open:0,candidates:[],samples:[],stats,maxFull:0,wide:true,
                hits:0,cross:0,avoided:0,from:{}}))throw Error('Transferred dependent root')
          }
        }
      }
      a.fastPlan=compared>0&&compared*2>=list.length
      r.after=after
      if(end){
        if(r.plannedTotal && BigInt(r.plannedTotal)!==BigInt(r.generated))throw Error('Ошибка подсчёта потока')
        if(r.total!==null && r.generated!==r.total)throw Error('Неполная генерация')
        r.total=r.generated
      }
    }
    // Give workers their roots before waiting for SQLite. No response
    // can run until this turn returns. finish() commits its own state.
    this.pump()
    // If results already have a pending checkpoint, it also covers the
    // planner's new tasks, generated counter and exact stream cursor.
    if(this.active!==a)return
    if(a.buffer){
      a.buffer.slices+=compared
      if(a.buffer.slices>=512)this.commit()
      return
    }
    if(!this.store.bank||ordered!==undefined||!a.started)this.commit()
    else this.deferCheckpoint().slices+=compared
    if(list?.length)a.started=true
  }
  signal(value){
    const flag=this.active?.signal
    if(flag&&Atomics.load(flag,0)!==value)Atomics.store(flag,0,value)
  }
  pump(){
    const a=this.active
    if(!a)return
    const {r,n,m}=a
    if(resources&&r.status==='running'&&performance.now()>=a.memoryTick&&r.done!==r.total){
      a.memoryTick=performance.now()+1000
      const mode=resources.pressure()
      if(mode==='reduce'&&r.workers>1){
        // receive() has already applied the entire batch. Never retire
        // a worker with an outstanding task or a pending batch.
        const idle=a.pool.findIndex(w=>w.task===null&&!w.batch)
        if(a.pool.length<r.workers||idle>=0){
          if(a.pool.length===r.workers){
            const [w]=a.pool.splice(idle,1)
            a.retired.add(w.worker)
            this.retire(w.worker)
          }
          a.growAt=performance.now()+30000
          r.workers--
          r.memoryNote='Свободной памяти мало. Обход продолжается, осталось воркеров ' + r.workers + '.'
          this.commit()
        }else a.memoryTick=0
      }else if(mode==='pause'){
        r.status='pausing'
        this.signal(2)
        r.reason='Память на исходе. Обход поставлен на паузу с сохранением позиции.'
        this.commit()
      }else if(r.lazy72&&mode==='ok'&&r.workers<a.requestedWorkers&&
               a.pool.length===r.workers&&performance.now()>=a.growAt&&resources.admit(1)===1){
        // The current pool is already resident. Charge one more worker
        // against available physical memory and keep the usual reserve.
        a.growAt=performance.now()+4000
        ++r.workers
        r.memoryNote=r.workers===a.requestedWorkers?null:
          'По доступной памяти запущено '+r.workers+' из '+a.requestedWorkers+' воркеров.'
        this.commit()
      }
    }
    if(['pausing','stopping'].includes(r.status)){
      if(!a.pool.some(w=>w.task!==null))return this.finish()
      if(!a.guard)a.guard=setTimeout(()=>{
        if(this.active!==a)return
        try{this.finish()}catch(e){this.fail(e)}
      },5000)
      return
    }
    if(r.status!=='running')return
    if(r.total!==null&&r.done===r.total)return this.finish()
    const waiting=parts.waiting(r,a.pool)
    // An untouched root can be expensive. Always keep an unassigned
    // reserve for peers even if just the last worker is returning.
    const share=Math.min(16,Math.max(1,Math.floor(waiting.length/r.workers)-1))
    // If single assignments leave no spare work, ask for exact
    // split points early. Only advance() can partition a returned suffix.
    const splitSoon=r.tasks.length<r.workers&&waiting.length+a.pool.filter(w=>w.task!==null).length<=r.workers
    for(let i=0;i<r.workers&&waiting.length;i++){
      let w=a.pool[i]
      if(!w){
        w={offset:0,ruleOffset:0,task:null,pageSerial:this.store.bank?.ram.serial||0}
        const knowledge=this.store.bank?.share()
        w.lessonId=knowledge?.lesson?.id
        w.worker=this.launch({role:'search',n,m,id74:a.id74,signal:a.signal,knowledge,ms:this.ms,maxMemo,origin:source(n,m),seed:this.store.seed},msg=>this.receive(w,msg))
        a.pool.push(w)
      }
      if(w.task!==null)continue
      const group=[waiting.shift()]
      // Group cheap, untouched roots only. Never reserve a suffix already
      // split for work stealing. Leave enough independent work for all peers.
      const current=group[0]
      if(!r.lazy72&&current.piece.key===0&&!current.piece.cursor&&current.task.parts.length===1){
        while(group.length<share&&waiting[0]?.piece.key===0&&!waiting[0].piece.cursor&&
              waiting[0].task.parts.length===1)group.push(waiting.shift())
      }
      const delta=this.store.series.slice(w.offset)
      w.offset=this.store.series.length
      w.root=current.task.index
      w.task=current.piece
      w.batch=group
      const tasks=group.map(({task,piece})=>({index:task.index,edges:task.edges,key:piece.key,
                                            cursor:piece.cursor,until:piece.until,section:piece.section}))
      const clauses=this.store.ruleLog?.slice(w.ruleOffset)||[]
      w.ruleOffset=this.store.ruleLog?.length||0
      const blocks=this.pageDelta(w)
      // A large lesson takes hundreds of milliseconds to prove again.
      // Rotate refreshes so the whole pool never stops for it together.
      const lesson=!a.teaching?this.store.bank?.lesson(w.lessonId):undefined
      if(lesson){
        w.lessonId=lesson.id
        a.teaching=w
      }
      w.dispatched=performance.now()
      w.worker.postMessage({tasks,delta,clauses,blocks,lesson,splitSoon,reduce:!!(this.reduction?.requested&&!this.reduction.error&&!this.reduction.blocked)})
    }
    // A long packet may hold roots or a splittable DFS suffix when a
    // peer finishes. Ask busy workers to return at a safe boundary.
    this.signal(a.pool.length<r.workers||a.pool.some(w=>w.task===null)?1:0)
    // Count work still assignable, not the roots already reserved by
    // other packets. A slow planner can now run while the pool is full.
    if(!a.planning && (r.lazy72 || r.tasks.length<r.workers*3 || waiting.length<r.workers*2&&r.tasks.length<=96) &&
         (r.total===null || r.generated<r.total)) {
      a.planning=true
      a.planner.postMessage({n,m,first:r.generated,count:r.lazy72?1024:a.fastPlan?96:Math.max(24,Math.min(96,r.workers*12)),after:r.after})
    }
    if(this.store.ruleLog?.length>maxRules*2){
      const cut=this.store.ruleLog.length-maxRules
      this.store.ruleLog.splice(0,cut)
      for(const w of a.pool)w.ruleOffset=Math.max(0,w.ruleOffset-cut)
    }
    if(this.store.series.length>maxMemo*2){
      const cut=this.store.series.length-maxMemo
      this.store.series.splice(0,cut)
      for(const w of a.pool)w.offset=Math.max(0,w.offset-cut)
    }
  }
  pageDelta(w){
    const ram=this.store.bank?.ram
    if(!ram)return
    const changes=ram.delta(w.pageSerial)
    w.pageSerial=ram.serial
    return changes
  }
  deferCheckpoint(){
    const a=this.active
    const buffer=a.buffer??={candidates:[],saved:[],proofs:[],rules:[],usage:new Map(),pending:new Set(),slices:0,began:performance.now()}
    if(!a.flush)a.flush=setTimeout(()=>{if(this.active===a)this.checkpoint()},400)
    return buffer
  }
  receive(w,{batch}){
    if(!Array.isArray(batch)||!batch.length||!w.batch||batch.length>w.batch.length)
      throw Error('Неверное число результатов в пакете')
    const a=this.active
    // One coordinator turn owns all mutations. Keep every result since
    // the previous checkpoint, including conflicts and complete root
    // proofs, until a single atomic run record covers all these slices.
    const buffer=this.deferCheckpoint()
    const {candidates,saved,proofs,rules,usage,pending}=buffer
    for(let i=0;i<batch.length;i++){
      const msg=batch[i]
      const proof=this.apply(w.batch[i],msg)
      if(proof)proofs.push(proof)
      candidates.push(...msg.candidates)
      for(const row of msg.saved)saved.push(row)
      if(msg.rules)rules.push(...msg.rules)
      if(msg.pending)for(const key of msg.pending)pending.add(key)
      // credit() is linear in hits and cells. Collapse writes to the
      // same fact across all workers, retaining exact accounting.
      if(msg.usage)for(const row of msg.usage){
        const prev=usage.get(row[0])
        if(!prev)usage.set(row[0],row)
        else {prev[1]+=row[1];prev[2]+=row[2]}
      }
    }
    if(a.teaching===w)a.teaching=null
    buffer.slices+=batch.length
    w.batch=null;w.task=null
    // Dispatch before verifying new knowledge and waiting for disk sync.
    // In-flight assignments still point to the first unvisited node.
    this.pump()
    if(this.active!==a)return
    if(a.buffer){
      // Candidate export reads SQLite directly. Never defer its visibility.
      // Two near-synchronous packet rounds fit the checkpoint interval.
      // When all search lanes have just refilled, overlap the save with
      // their work. Keep the original deadline and forced saves unchanged.
      const now=performance.now()
      const overlap=this.ms>=160&&this.ms<=350&&now-buffer.began>=this.ms*0.8&&
        a.pool.length===a.r.workers&&a.pool.every(lane=>lane.task!==null&&now-lane.dispatched<=this.ms/3)
      if(overlap||!this.store.bank||candidates.length||buffer.slices>=512||
         saved.length+rules.length+usage.size>=4096||pending.size>=16384)this.commit()
    }
    if(this.active?.pool.includes(w)&&!w.task){
      const blocks=this.pageDelta(w)
      if(blocks)w.worker.postMessage({pagesOnly:true,blocks})
    }
  }
  apply({task:expected,piece},msg){
    const {r}=this.active
    if(msg.index!==expected.index||piece.key!==msg.key)throw Error('Изменился номер ветви')
    const pos=r.tasks.findIndex(t=>t.index===msg.index)
    if(pos<0||(!msg.done)!==!!msg.cursor||msg.candidates.length!==msg.open)throw Error('Неверный результат порции')
    const task=r.tasks[pos]
    if(task!==expected)throw Error('Изменилась стартовая задача')
    parts.advance(r,task,piece,msg)
    task.open+=msg.open
    task.independent &&= !msg.stats.byMap&&!msg.stats.byPair
    task.wide &&= msg.wide
    task.maxFull=Math.max(task.maxFull,msg.maxFull)
    r.fullWidth=Math.max(r.fullWidth,task.maxFull)
    if(!task.parts.length){
      r.tasks.splice(pos,1);r.done++
    }
    if(r.dense67){
      // A slower worker may still be constructing its first matrix when
      // another worker has published a concrete pairing. Retain the last
      // complete example and its matching quotas as a single unit.
      if(!r.tree7||!r.treeProfile?.rowLinks||msg.treeProfile?.rowLinks){
        r.preview=msg.preview||[]
        r.denseKey=msg.denseKey
        if(r.tree7)r.treeProfile=msg.treeProfile
      }
    }else r.preview=task.edges
    r.tests+=msg.tests
    r.open+=msg.open
    if(r.samples.length<3)r.samples.push(...msg.samples.slice(0,3-r.samples.length))
    for(const [k,v] of Object.entries(msg.stats))r.stats[k]=(k==='maxDepth'||k==='maxColumn72')?Math.max(r.stats[k]||0,v):(r.stats[k]||0)+v
    const u=r.reuse
    u.hits+=msg.hits;u.cross+=msg.cross;u.avoided+=msg.avoided;u.derived+=msg.derived||0
    for(const [s,v] of Object.entries(msg.from))u.from[s]=(u.from[s]||0)+v
    return !r.dense67&&!task.parts.length&&!task.open&&task.independent?{...task,n:this.active.n,m:this.active.m}:null
  }
  commit(){
    const a=this.active,r=a.r,b=a.buffer
    if(a.flush)clearTimeout(a.flush)
    a.flush=null
    const now=performance.now()
    r.elapsed+=(now-a.tick)/1000
    a.tick=now
    r.updatedAt=stamp()
    this.store.save(r,b?.candidates,b?.saved,b?.proofs,b?.rules,b?[...b.usage.values()]:[],b?[...b.pending]:[])
    a.buffer=null
  }
  retire(worker){
    const end=worker.terminate()
    if(end?.then){
      this.retiring.add(end)
      const cleared=()=>this.retiring.delete(end)
      end.then(cleared,cleared)
    }
  }
  stopPool(){
    const a=this.active
    this.active=null
    clearTimeout(a.guard)
    if(a.flush)clearTimeout(a.flush)
    if(a.id74){
      this.store.add74=null
      clearImmediate(a.publish74)
      require('./engine/backend.cjs').native.index74(1,a.id74,new Int32Array())
    }
    for(const worker of [a.compiler,a.planner,...a.pool.map(w=>w.worker)]){
      if(worker)this.retire(worker)
    }
  }
  finish(){
    const {r}=this.active
    if(r.total!==null&&r.done===r.total){
      if(r.tasks.length||r.generated!==r.total)throw Error('Очередь не пуста')
      r.status=r.open?'open':'excluded'
      if(!r.reason)r.reason=r.open?'Остались спаривания без решения. Требуется отдельная проверка в группе без кручения.':
        'Все старты исчерпаны. Для заданных размеров спариваний, прошедших проверки, нет.'
    }else if(['pausing','stopping'].includes(r.status)){
      r.status=r.status==='pausing'?'paused':'stopped'
    }else throw Error('Преждевременное завершение')
    parts.makeGroups(r)
    if(r.groups&&r.groups.list.reduce((v,b)=>v+b.closed,0)!==r.done)throw Error('Неполная статистика очереди')
    this.commit()
    this.stopPool()
    this.store.snapshot()
  }
  fail(e){
    console.error(e)
    const r=this.active?.r
    if(!r)return
    this.stopPool()
    try{
      this.runs=this.store.load()
      const last=this.runs.get(r.id)
      if(!last)throw e
      last.status='error'
      last.reason='Прервано. '+e.message
      this.store.save(last)
    }catch(err){
      this.failed='Сбой записи. Проверьте свободное место и перезапустите сервер. '+err.message
      r.status='error';r.reason=this.failed
    }
  }
  async close(){
    this.closing=true
    if(this.releaseTask)clearImmediate(this.releaseTask)
    // Keep 'running' on a service restart. Pending work still has its original cursor.
    this.checkpoint()
    if(this.active)this.stopPool()
    await this.reduction?.close()
    await Promise.allSettled([...this.retiring])
    await this.store.close()
  }
}
module.exports={Jobs,limits,swap,estimate,webEstimate,bad,carries}
