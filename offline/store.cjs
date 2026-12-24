'use strict'
// This module replaces ./store.cjs inside the offline bundle.
const {createHash}=require('node:crypto')
const {checkTask}=require('./parts.cjs')
const {solveRelations}=require('./engine/index.cjs')
const seed=require('./transfer/seed.json')
const version=__VERSION__, maxMemo=24000, maxRoots=120000
const sha=s=>createHash('sha256').update(s).digest('hex')
const digest=x=>sha(JSON.stringify(x))
const names=['runs','candidates','memo','roots','meta']
const valid=k=>Number.isSafeInteger(k)&&k>=0
function check(r){
  if(r.version===version && r.groups && r.groups.list.some(b=>!Number.isSafeInteger(b.closed)||b.finished<b.closed||b.extra<0))
    throw Error('Повреждены итоги ветвей')
  for(const t of r.tasks)checkTask(t)
  if(![r.n,r.m,r.done,r.generated,r.tests,r.open].every(valid)||r.n<1||r.m<1||
      !Array.isArray(r.tasks)||r.tasks.length+r.done!==r.generated||
      new Set(r.tasks.map(t=>t.index)).size!==r.tasks.length||
      r.tasks.some(t=>!valid(t.index)||t.index>=r.generated)||
      (r.total!==null&&(!valid(r.total)||r.generated>r.total))||
      (['excluded','open'].includes(r.status)&&(r.done!==r.total||r.tasks.length||
       (r.status==='excluded')!==(r.open===0))))throw Error('Неверные счётчики или очередь '+r.id)
}
function openDatabase(){
  return new Promise((resolve,reject)=>{
    const request=indexedDB.open('kaplansky-turbo6-offline',1)
    let blocked=false
    request.onupgradeneeded=()=>{
      const db=request.result
      for(const name of names)if(!db.objectStoreNames.contains(name))db.createObjectStore(name)
    }
    request.onsuccess=()=>blocked?request.result.close():resolve(request.result)
    request.onerror=()=>reject(request.error)
    request.onblocked=()=>{blocked=true;reject(Error('Другая вкладка блокирует хранилище.'))}
  })
}
function readDatabase(db){
  return new Promise((resolve,reject)=>{
    const tx=db.transaction(names,'readonly'), requests={}
    for(const name of names)requests[name]=tx.objectStore(name).getAll()
    tx.onabort=()=>reject(tx.error||Error('Чтение отменено.'))
    tx.oncomplete=()=>resolve(Object.fromEntries(names.map(k=>[k,requests[k].result])))
  })
}
// All requests are issued in the same live IDB transaction, including the
// revision check. A stale tab must never overwrite a newer checkpoint.
function writeDatabase(db,revision,changes){
  return new Promise((resolve,reject)=>{
    const tx=db.transaction(names,'readwrite')
    let failure
    tx.oncomplete=()=>resolve()
    tx.onabort=()=>reject(failure||tx.error||Error('Запись отменена.'))
    const meta=tx.objectStore('meta'), req=meta.get('revision')
    req.onsuccess=()=>{
      try{
        if((req.result??0)!==revision-1)throw Error('Другая вкладка изменила расчёты.')
        for(const [name,op,key,row] of changes){
          const store=tx.objectStore(name)
          if(op==='delete')store.delete(key)
          else store[op](row,key)
        }
        meta.put(revision,'revision')
      }catch(e){failure=e;tx.abort()}
    }
  })
}
class Store {
  constructor(){
    this.memo=new Map()
    this.series=[]
    this.records=new Map()
    this.pairings=new Map()
    this.roots=new Map()
    this.rootOrder=new Set()
    this.memoOrder=new Set()
    this.seed=0
    this.serial=0
    this.generation=this.copied=0
    this.pending=Promise.resolve()
    this.copyWarning=null
    this.db=null
  }
  warn(e){
    if(!this.copyWarning)this.copyWarning='Изменения остаются только в памяти этой вкладки. '+e.message
    this.db?.close()
    this.db=null
  }
  async init(){
    if(seed.version!==1)throw Error('Неверная версия начального архива.')
    for(const [rank,R,reason,origin='6×10'] of seed.items){
      if(!['failed','solvable'].includes(reason)||solveRelations(rank,R)!==reason)
        throw Error('Не пройдена проверка начального архива.')
      this.learn([JSON.stringify([rank,R]),reason,origin])
    }
    this.seed=this.memo.size
    let data
    try{
      this.db=await openDatabase()
      this.db.onversionchange=()=>this.warn(Error('Изменилась версия хранилища.'))
      data=await readDatabase(this.db)
    }catch(e){this.warn(e);return this}
    this.generation=this.copied=data.meta[0]??0
    if(!valid(this.generation))throw Error('Неверная ревизия хранилища.')
    for(const row of data.runs)this.records.set(row.id,row)
    for(const {id,idx,edges,digest:hash} of data.candidates){
      const list=this.pairings.get(id)||[]
      if(!this.records.has(id)||idx!==list.length||digest([id,idx,edges])!==hash)
        throw Error('Повреждён список кандидатов '+id)
      list.push(edges)
      this.pairings.set(id,list)
    }
    this.load()
    const byAge=(a,b)=>a.seq-b.seq
    for(const item of data.roots.sort(byAge)){
      const {key,width,proof,seq}=item
      if(!valid(seq)||digest([key,width,proof])!==item.digest)continue
      this.serial=Math.max(this.serial,seq)
      this.rememberRoot(item)
    }
    const old=data.memo.sort(byAge)
    for(const {key,seq} of old){
      this.memoOrder.add(key)
      if(valid(seq))this.serial=Math.max(this.serial,seq)
    }
    // Reprove persisted group certificates even after a solver upgrade.
    for(const {key,reason,origin,digest:hash} of old.slice(Math.max(0,old.length-maxMemo+this.seed))){
      if(digest([key,reason,origin])!==hash||!['failed','solvable'].includes(reason))continue
      try{
        const [rank,R]=JSON.parse(key)
        if(JSON.stringify([rank,R])===key&&solveRelations(rank,R)===reason)this.learn([key,reason,origin])
      }catch{}
    }
    return this
  }
  learn(row){
    if(this.memo.has(row[0]))return false
    this.memo.set(row[0],row)
    this.series.push(row)
    if(this.memo.size>maxMemo)this.memo.delete(this.memo.keys().next().value)
    return true
  }
  compact(){this.series=[...this.memo.values()]}
  load(){
    const runs=new Map()
    for(const {id,rec,digest:hash} of this.records.values()){
      if(sha(rec)!==hash)throw Error('Повреждена контрольная сумма состояния '+id)
      const r=JSON.parse(rec)
      // The 7.1.0 offline traversal uses the same v71 cursors and order.
      if(r.version==='dacd3a50664dd4497963b11e853ad90dfa4b862c8b5a1e73ede0fb97d6a20d95')r.version=version
      check(r)
      if(r.id!==id||(this.pairings.get(id)?.length||0)!==r.open)throw Error('Ошибка списка кандидатов '+id)
      if(r.version!==version){
        r.status='incompatible'
        r.reason='Версия алгоритма изменилась. Для этого размера нужен новый проход.'
      }
      runs.set(id,r)
    }
    return runs
  }
  rememberRoot(item){
    const {key,width}=item
    const list=this.roots.get(key)||new Map()
    this.rootOrder.delete(list.get(width))
    list.set(width,item)
    this.roots.set(key,list)
    this.rootOrder.add(item)
    if(this.rootOrder.size>maxRoots){
      const old=this.rootOrder.values().next().value
      this.rootOrder.delete(old)
      const bucket=this.roots.get(old.key)
      bucket.delete(old.width)
      if(!bucket.size)this.roots.delete(old.key)
      return old
    }
  }
  matchRoot(n,m,edges){
    const list=this.roots.get(JSON.stringify([n,edges]))
    if(!list)return null
    for(const width of [...list.keys()].sort((a,b)=>b-a)){
      if(width===m)continue
      const t=JSON.parse(list.get(width).proof)
      if(t.version!==version||!(t.maxFull<m))continue
      // A proof that used root priority must have the same ordering
      // and the same eligible competing centres at either width.
      const sameOrder=n!==width && n!==m && !(n===6&&width===10) &&
        (!(n&1) || (3*n>2*width)===(3*n>2*m))
      const compatible=t.independent||sameOrder
      if(m<width&&compatible||m>width&&t.independent&&t.wide)return n+'×'+width
    }
    return null
  }
  save(r,candidates=[],saved=[],proof){
    check(r)
    const id=r.id,list=this.pairings.get(id)||[]
    if(list.length+candidates.length!==r.open)throw Error('Неверное число кандидатов '+id)
    const fresh=saved.filter(row=>!this.memo.has(row[0]))
    r.reuse.saved+=fresh.length
    // Only immutable strings and new records cross the async boundary.
    const rec=JSON.stringify(r),record={id,rec,digest:sha(rec)}
    const changes=[['runs','put',id,record]]
    for(const E of candidates){
      const idx=list.length,edges=JSON.stringify(E)
      changes.push(['candidates','add',[id,idx],{id,idx,edges,digest:digest([id,idx,edges])}])
      list.push(edges)
    }
    this.pairings.set(id,list)
    this.records.set(id,record)
    for(const itemProof of Array.isArray(proof)?proof:proof?[proof]:[]){
      const {n,m,edges,maxFull,independent,wide}=itemProof
      const key=JSON.stringify([n,edges]),t=JSON.stringify({version,maxFull,independent,wide})
      const item={key,width:m,proof:t,digest:digest([key,m,t]),seq:++this.serial}
      const old=this.rememberRoot(item)
      changes.push(['roots','put',[key,m],item])
      if(old)changes.push(['roots','delete',[old.key,old.width]])
    }
    for(const row of fresh){
      if(!this.learn(row))continue
      const [key,reason,origin]=row
      this.memoOrder.delete(key)
      this.memoOrder.add(key)
      changes.push(['memo','put',key,{key,reason,origin,digest:digest(row),seq:++this.serial}])
      if(this.memoOrder.size>maxMemo){
        const old=this.memoOrder.values().next().value
        this.memoOrder.delete(old)
        changes.push(['memo','delete',old])
      }
    }
    const next=++this.generation
    if(this.db)this.pending=this.pending.then(async()=>{
      if(!this.db)return
      await writeDatabase(this.db,next,changes)
      this.copied=next
    }).catch(e=>this.warn(e))
  }
  *candidates(id,limit=Infinity){
    const list=this.pairings.get(id)||[]
    for(let i=0;i<Math.min(limit,list.length);i++)yield JSON.parse(list[i])
  }
  snapshot(){return this.pending}
  async close(){
    await this.snapshot()
    this.db?.close()
    this.db=null
  }
}
module.exports={Store,version,maxMemo}
