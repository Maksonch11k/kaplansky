'use strict'
// Only the coordinator writes to the knowledge database. Workers have
// read-only connections. In-flight ranges are replayable after a crash.
const path=require('node:path')
const os=require('node:os')
const {Worker}=require('node:worker_threads')
const {digest}=require('./verify.cjs')
const {native}=require('../engine/backend.cjs')
const {arity,covers,valid,indexWord,deletionHints}=require('./reduce.cjs')
const resources=require('../resources.cjs')
const archiveSize=383271
const maxWorkers=()=>native?.refine?os.availableParallelism():0
function count(x){
  if(typeof x==='string'&&/^\d+$/.test(x))x=Number(x)
  if(!Number.isSafeInteger(x)||x<0||x>maxWorkers()){
    const e=Error('Число потоков сокращения должно быть от 0 до '+maxWorkers()+'.')
    e.httpCode=400;throw e
  }
  return x
}
function hideArchive(bank,i){
  Atomics.or(bank.archiveHidden,i>>>5,1<<(i&31))
  Atomics.store(bank.changes,1,1)
}
// The sole writer rebuilds its exact membership index from the durable
// FIFO. Random mutations of this expendable b-tree no longer fill the WAL.
// Keep the original constraint for a legacy file opened directly.
function installQueue(db){
  if(db.prepare('PRAGMA main.index_list(reduce_pending)').all().some(i=>i.origin==='u'))return
  if((process.env.KAP_KNOWLEDGE_RAM||'full')==='full'){
    // Keep the entire deduplication index resident. The FIFO itself
    // remains transactional and survives a crash or a restart.
    db.exec('PRAGMA temp_store=MEMORY')
  }else{
    const cache=Math.min(131072,Math.max(8192,Math.floor((resources.available()-896)*64)))
    db.exec('PRAGMA temp_store=FILE; PRAGMA temp.cache_size=-'+cache)
  }
  // TEMP triggers participate in the same statement and transaction as
  // the queue mutation. Rollbacks retain the original set of keys. Only
  // successful inserts add a key, including for INSERT OR IGNORE.
  db.exec(`CREATE TEMP TABLE pending_keys(key TEXT PRIMARY KEY) WITHOUT ROWID;
    INSERT INTO pending_keys SELECT key FROM main.reduce_pending ORDER BY key;
    CREATE TEMP TRIGGER reduce_duplicate BEFORE INSERT ON main.reduce_pending
      WHEN EXISTS(SELECT 1 FROM pending_keys WHERE key=NEW.key) BEGIN
        SELECT RAISE(IGNORE);
      END;
    CREATE TEMP TRIGGER reduce_insert AFTER INSERT ON main.reduce_pending BEGIN
      INSERT INTO pending_keys VALUES(NEW.key);
    END;
    CREATE TEMP TRIGGER reduce_delete AFTER DELETE ON main.reduce_pending BEGIN
      DELETE FROM pending_keys WHERE key=OLD.key;
      SELECT CASE WHEN changes()<>1 THEN RAISE(ABORT,'Missing pending key') END;
    END;
    CREATE TEMP TRIGGER reduce_immutable BEFORE UPDATE OF key ON main.reduce_pending BEGIN
      SELECT RAISE(ABORT,'Immutable pending key');
    END;`)
}
function install(bank){
  const db=bank.db
  if(!db.prepare('PRAGMA table_info(facts)').all().some(x=>x.name==='covered'))
    db.exec('ALTER TABLE facts ADD COLUMN covered INTEGER')
  db.exec(`CREATE VIEW IF NOT EXISTS live_facts AS SELECT * FROM facts WHERE covered IS NULL;
    CREATE TABLE IF NOT EXISTS reduce_pending(id INTEGER PRIMARY KEY,key TEXT NOT NULL,origin TEXT NOT NULL);
    CREATE TABLE IF NOT EXISTS reduce_state(id INTEGER PRIMARY KEY,data TEXT NOT NULL);
    CREATE TABLE IF NOT EXISTS reduce_words(id INTEGER PRIMARY KEY,rank INTEGER,word INTEGER,len INTEGER);
    CREATE INDEX IF NOT EXISTS reduce_anchor ON reduce_words(rank,word,len);
    CREATE TABLE IF NOT EXISTS reduce_archive(ordinal INTEGER PRIMARY KEY,child INTEGER NOT NULL);
    CREATE TABLE IF NOT EXISTS reduce_short(id INTEGER PRIMARY KEY,source TEXT NOT NULL);`)
  installQueue(db)
  // Sole writer. Change the count only after successful commits.
  bank.pendingCount=db.prepare('SELECT count(*) AS n FROM reduce_pending').get().n
  bank.enqueue=db.prepare('INSERT OR IGNORE INTO reduce_pending(key,origin) VALUES(?,?)')
  for(const r of db.prepare('SELECT ordinal FROM reduce_archive').iterate())hideArchive(bank,r.ordinal)
}
const init=()=>({scan:0,stop:0,coverage:0,coveredTo:0,archive:0,rounds:0,inspected:0,checked:0,
  incoming:0,unproved:0,shortened:0,removed:0,covered:0,archived:0,discovered:0,folded:0})
class Maintenance{
  constructor(store,{workers=0,archive=true,onUpdate=()=>{},batch=0,searching=()=>false}={}){
    this.store=store;this.bank=store.bank;this.batch=batch;this.onUpdate=onUpdate;this.searching=searching
    const db=this.db=this.bank.db
    this.archives=archive&&process.env.KAP_DISABLE_ARCHIVE!=='1'
    this.high=db.prepare('SELECT coalesce(max(id),0) AS id FROM facts')
    this.read=db.prepare('SELECT id,key,reason,origin,digest,kind,tag FROM live_facts WHERE id>? AND id<=? ORDER BY id LIMIT ?')
    this.waiting=db.prepare('SELECT id,key,origin,1 AS kind FROM reduce_pending WHERE id>? ORDER BY id LIMIT ?')
    this.scanRows=db.prepare('SELECT f.id,f.key,f.reason,f.origin,f.digest,f.kind,f.tag,s.source FROM live_facts f LEFT JOIN reduce_short s ON s.id=f.id WHERE f.id>? AND f.id<=? ORDER BY f.id LIMIT ?')
    this.find=db.prepare('SELECT id,kind,key,tag,reason,origin,digest,covered FROM facts WHERE key=?')
    this.lookup=db.prepare('SELECT id,kind,key,tag,reason,origin,digest,covered FROM facts WHERE id=?')
    this.setState=db.prepare('INSERT OR REPLACE INTO reduce_state VALUES(1,?)')
    this.mark=db.prepare('UPDATE facts SET covered=? WHERE id=? AND covered IS NULL')
    this.index=db.prepare('INSERT OR IGNORE INTO reduce_words VALUES(?,?,?,?)')
    this.skip=db.prepare('INSERT OR IGNORE INTO reduce_archive VALUES(?,?)')
    this.drop=db.prepare('DELETE FROM reduce_pending WHERE id=?')
    this.short=db.prepare('INSERT OR IGNORE INTO reduce_short VALUES(?,?)')
    this.metrics={...init(),...JSON.parse(db.prepare('SELECT data FROM reduce_state WHERE id=1').get()?.data||'{}')}
    // Revisit old cheap deletion trials once after enabling deep proofs.
    // These are minimizer cursors only, independent of the search tree.
    const deep=process.env.KAP_REDUCE_DEEP==='1'
    if(deep&&!this.metrics.deep)Object.assign(this.metrics,{scan:0,stop:0,coverage:0,coveredTo:0})
    this.metrics.deep=deep
    this.pool=[];this.stopping=new Set();this.tick=0;this.serial=0;this.closed=false
    this.lastLane=null
    this.configure(workers)
  }
  info(){
    const m=this.metrics
    return {...m,requested:this.requested,workers:this.pool.length,max:maxWorkers(),pending:this.bank.pendingCount,
      remaining:Math.max(0,this.high.get().id-m.scan),archiveSize:this.archives?archiveSize:0,
      state:this.error?'error':!this.requested?'off':this.blocked?'memory':this.wave?.lane||this.lastLane||'idle',error:this.error||null}
  }
  stopPool(){
    clearTimeout(this.timer);this.wave=this.ahead=null
    for(const w of this.pool){
      const p=w.terminate()
      this.stopping.add(p)
      p.then(()=>this.stopping.delete(p),()=>this.stopping.delete(p))
    }
    this.pool=[]
  }
  configure(n){
    n=count(n)
    if(this.closed||this.requested===n&&!this.error)return
    this.stopPool()
    this.error=null;this.blocked=false;this.requested=n
    if(n)this.schedule(0)
  }
  async close(){
    this.closed=true;this.stopPool()
    await Promise.allSettled([...this.stopping])
  }
  failed(e){
    this.error=e.message||String(e)
    console.error('Background minimization paused:',this.error)
    this.stopPool()
  }
  schedule(ms){
    if(!this.requested||this.error||this.closed)return
    clearTimeout(this.timer)
    this.timer=setTimeout(()=>{try{this.pump()}catch(e){this.failed(e)}},ms)
    this.timer.unref?.()
  }
  spawn(){
    const worker=new Worker(path.join(__dirname,'reduce.cjs'),{workerData:{role:'reduce',
      file:this.bank.file,bits:this.bank.pairBits,pairShapes:this.bank.pairShapes,ram:this.bank.ram.share(),reads:this.bank.reads}})
    worker.pageSerial=this.bank.ram.serial
    worker.on('message',list=>{
      if(!this.pool.includes(worker))return
      try{
        const front=this.wave
        const wave=front?.tasks.has(worker)?front:this.ahead
        const part=wave?.tasks.get(worker)
        if(!part||!Array.isArray(list)||list.length!==part.rows.length)throw Error('Invalid minimizer batch')
        wave.tasks.delete(worker)
        for(let i=0;i<list.length;i++)wave.results[part.offset+i]=list[i]
        if(wave.next<wave.rows.length)this.give(worker,wave)
        else if(wave===front)this.prefetch(front)
        // The second wave consists solely of independent pending keys.
        // Never advance its cursor before the first transaction commits.
        while(this.wave&&!this.wave.tasks.size&&this.wave.next===this.wave.rows.length){
          this.finish(this.wave)
          this.wave=this.ahead;this.ahead=null
        }
        if(!this.wave)this.schedule(0)
      }catch(e){this.failed(e)}
    })
    worker.on('error',e=>{if(this.pool.includes(worker))this.failed(e)})
    worker.on('exit',code=>{if(this.pool.includes(worker))this.failed(Error('Minimizer exited '+code))})
    this.pool.push(worker)
  }
  pageDelta(worker){
    const ram=this.bank.ram,blocks=ram.delta(worker.pageSerial)
    worker.pageSerial=ram.serial
    return blocks
  }
  releasePages(){
    for(const worker of this.pool){
      const blocks=this.pageDelta(worker)
      if(blocks)worker.postMessage({pagesOnly:true,blocks})
    }
  }
  pump(){
    if(this.closed||!this.requested||this.wave||this.error)return
    if(this.stopping.size)return this.schedule(100)
    const pressure=resources.pressure()
    if(pressure!=='ok'){
      this.stopPool();this.blocked=true;return this.schedule(2000)
    }
    const available=resources.available()
    const reserve=process.platform==='win32'?480:736
    // Allow room for the rest of the machine. Reduce this pool first.
    const add=Math.max(0,Math.floor((available-reserve)/96))
    const total=Math.min(this.requested,this.pool.length+add)
    this.blocked=!total
    if(!total)return this.schedule(2000)
    const task=this.take(total)
    this.lastLane=task?.lane||null
    if(!task)return this.schedule(750)
    const jobs=Math.min(task.rows.length,total)
    while(this.pool.length<jobs)this.spawn()
    this.wave=this.partition(task,jobs)
    for(let i=0;i<jobs&&this.wave.next<task.rows.length;i++)this.give(this.pool[i],this.wave)
  }
  partition(task,jobs){
    const count=task.rows.length
    const width=Math.max(1,Math.ceil(count/(jobs*(jobs>1?6:1))))
    return {...task,serial:++this.serial,tasks:new Map(),results:new Array(count),next:0,width}
  }
  prefetch(front){
    if(front.prefetched||this.batch||this.closed)return
    if(!this.ahead){
      const offset=front.lane==='pending'?front.rows.at(-1).id:0
      const available=this.bank.pendingCount-(offset?front.rows.length:0)
      if(available<this.pool.length*4||resources.pressure()!=='ok')return
      // Only a SELECT. Stopping either wave replays all uncommitted keys.
      const rows=this.waiting.all(offset,Math.min(1024,512*this.pool.length))
      if(!rows.length)return
      this.ahead=this.partition({lane:'pending',rows,prefetched:true},this.pool.length)
    }
    const ahead=this.ahead
    for(const w of this.pool){
      if(ahead.next>=ahead.rows.length)break
      if(!front.tasks.has(w)&&!ahead.tasks.has(w))this.give(w,ahead)
    }
  }
  give(worker,wave){
    const {lane,next:offset,width}=wave
    const rows=wave.rows.slice(offset,offset+width)
    wave.next+=rows.length
    wave.tasks.set(worker,{offset,rows})
    let deletions
    if(lane==='scan'&&!worker.sentDeletions){
      deletions=deletionHints()?.buffer
      worker.sentDeletions=true
    }
    worker.postMessage({lane,rows,deletions,serial:wave.serial,blocks:this.pageDelta(worker),revisit:lane==='archive'&&!!this.metrics.archiveRounds})
  }
  take(total){
    const m=this.metrics
    // Fair rotation prevents new conflicts from starving archived rules.
    // Amortize FULL WAL commits, particularly for the two fast queues.
    // Bound the expensive re-proofs in finish() independent of CPU count.
    const lanes=this.bank.pendingCount>=4096?
      ['pending','scan','pending','archive','pending','coverage','pending']:
      ['pending','scan','pending','archive','coverage']
    for(let k=0;k<lanes.length;k++){
      const lane=lanes[this.tick++%lanes.length]
      const quota=this.batch?Math.min(2048,total*this.batch):
        lane==='pending'?Math.min(1024,512*total):
        lane==='archive'?Math.min(4096,1024*total):
        // Reproofs and writes for this lane dominate the coordinator
        // during a fresh import. Keep other lanes unchanged and restore
        // bulk scanning automatically while the search is paused.
        lane==='scan'?Math.min(this.searching()?384:768,192*total):Math.min(2048,384*total)
      if(lane==='pending'){
        const rows=this.waiting.all(0,quota)
        if(rows.length)return {lane,rows}
      }else if(lane==='archive'){
        if(!this.archives)continue
        const pairs=this.bank.stats.pairs||0
        if(m.archive>=archiveSize){
          if(pairs<=(m.archivePairs||0))continue
          m.archive=0
        }
        if(!m.archive)m.archivePairs=pairs
        const rows=[]
        let end=m.archive
        while(end<archiveSize&&rows.length<quota){
          const i=end++
          if(!(this.bank.archiveHidden[i>>>5]&(1<<(i&31))))rows.push(i)
        }
        if(rows.length)return {lane,end,rows}
        m.archive=end
      }else if(lane==='scan'){
        const end=this.high.get().id
        if(m.scan>=end)continue
        const rows=this.scanRows.all(m.scan,end,quota)
        if(rows.length)return {lane,rows,end:rows.length===quota?rows.at(-1).id:end}
        m.scan=end
      }else{
        if(!m.stop){
          if(!m.scan||m.coveredTo>=m.scan)continue
          // During an initial import avoid rescanning the same prefix at
          // each small increment. Always cover the final partial window.
          if(m.scan<this.high.get().id&&m.scan-m.coveredTo<Math.max(4096,Math.floor(m.coveredTo/4)))continue
          m.stop=m.scan;m.coverage=0
        }
        const rows=this.read.all(m.coverage,m.stop,quota)
        if(rows.length)return {lane,rows,end:rows.length===quota?rows.at(-1).id:m.stop}
        m.coveredTo=m.stop;m.stop=0;m.coverage=0;m.rounds++
      }
    }
  }
  finish({lane,rows,results,end}){
    const b=this.bank,db=this.db,m={...this.metrics}
    const fresh=[],hidden=[],skip=[],indexed=[]
    let systems=0,pairs=0
    const retire=(parent,child)=>{
      if(!parent||parent.covered!=null||parent.id===child.id)return
      if(parent.kind!==child.kind||!covers(child.key,parent.key,parent.kind))throw Error('Missing subsumption proof')
      if(this.mark.run(child.id,parent.id).changes){
        hidden.push(parent);m.covered++
        if(lane==='coverage')m.folded++
      }
    }
    const proven=new Map()
    const admit=(r,proof)=>{
      const known=proven.get(proof.key)
      if(known&&known.reason===proof.reason)return known
      let child=this.find.get(proof.key)
      const kind=+(proof.reason==='pair')
      if(!child){
        const {key,reason}=proof,origin=r.origin
        const now=performance.now()
        // Reprove the final result before publishing. Worker messages and
        // coverage hashes on their own must never authorize pruning.
        if(!valid({key,kind,reason,origin,digest:digest(key,reason,origin)}))throw Error('Unconfirmed reduced rule')
        const us=Math.max(1,Math.min(5000,Math.round((performance.now()-now)*1000)))
        if(!b.write(key,reason,origin,us,null,JSON.parse(key),true))throw Error('Rule insertion failed')
        child=this.find.get(key)
        // Only a completed deletion pass can claim a fixed point.
        this.short.run(child.id,lane==='scan'||lane==='pending'?'fixed63':lane)
        fresh.push(child)
        if(kind)pairs++
        else systems++
        m.discovered++
      }else{
        // Reuse a still shorter active proof if this one is already retired.
        let steps=0
        while(child?.covered!=null&&++steps<=1024)child=this.lookup.get(child.covered)
        if(!child||child.covered!=null||child.kind!==kind||!valid(child)||
           child.key!==proof.key&&!covers(child.key,proof.key,kind))return
      }
      // Pending rows never retire an existing child in this transaction.
      if(lane==='pending')proven.set(proof.key,child)
      return child
    }
    let dropped=0
    db.exec('BEGIN IMMEDIATE')
    try{
      for(let j=0;j<rows.length;j++){
        let row=rows[j]
        const proof=results[j]
        if(lane==='pending'){
          if(!this.drop.run(row.id).changes)throw Error('Missing pending proposal')
          dropped++;m.incoming++
        }
        if(lane==='scan'&&row.source==='fixed63'&&(row.kind||!m.deep))m.reusedMinima=(m.reusedMinima||0)+1
        if(lane==='coverage')m.checked++
        else m.inspected++
        if(proof===null){m.unproved++;continue}
        if(!proof){
          if(lane==='scan'&&!row.kind){
            const word=indexWord(row.key)
            this.index.run(row.id,...word)
            indexed.push([row,...word])
          }
          continue
        }
        if(lane==='archive')row={key:proof.original,kind:1,origin:'v4',ordinal:row}
        const child=admit(row,proof)
        if(!child)continue
        if(lane==='pending'){
          // Raw proposals may require all n rows. They are never inserted
          // themselves, only the newly verified conclusion is published.
          const n=JSON.parse(row.key)[0],scope=JSON.parse(child.key)[0]
          if(scope&&scope!==n)throw Error('Wrong conflict scope')
        }else if(lane==='archive'){
          if(!covers(child.key,row.key,1))throw Error('Archive replacement lacks proof')
          if(this.skip.run(row.ordinal,child.id).changes){skip.push(row.ordinal);m.archived++}
          retire(this.find.get(row.key),child)
        }else retire(row,child)
        const d=arity(row.key,row.kind)-arity(child.key,child.kind)
        if(d>0){m.shortened++;m.removed+=d}
      }
      if(lane!=='pending')m[lane]=end
      if(lane==='archive'&&end===archiveSize)m.archiveRounds=(m.archiveRounds||0)+1
      if(lane==='coverage'&&m.coverage>=m.stop){
        m.coveredTo=m.stop;m.coverage=0;m.stop=0;m.rounds++
      }
      if(systems)b.add.run('systems',systems)
      if(pairs)b.add.run('pairs',pairs)
      this.setState.run(JSON.stringify(m))
      db.exec('COMMIT')
    }catch(e){db.exec('ROLLBACK');throw e}
    if(lane==='pending'){
      // Remember only completed proposals. Reconfiguration or a failed
      // transaction must leave the entire prior wave replayable.
      const cache=b.recentConflicts
      if(cache.size+rows.length>65536)cache.clear()
      for(const row of rows)cache.add(row.key)
    }
    b.pendingCount-=dropped
    this.metrics=m
    b.stats.systems=(b.stats.systems||0)+systems
    b.stats.pairs=(b.stats.pairs||0)+pairs
    if(b.hot){
      for(const r of fresh)if(!r.kind)b.hot.add(r.key,false,true)
      for(const r of hidden)if(!r.kind)b.hot.hide(r.key)
    }
    for(const r of fresh)b.ram.push(r.key,r.kind,r.reason,r.origin,r.digest,r.tag,
      r.kind?JSON.parse(r.key)[0]:0,r.kind?null:require('./knowledge.cjs').anchor(...JSON.parse(r.key)),true)
    for(const [row,...word] of indexed)b.ram.indexWord(row.key,row.tag,...word)
    for(const r of hidden)b.ram.hide(r.key,r.tag,r.kind)
    for(const i of skip)hideArchive(b,i)
    if(fresh.length||hidden.length||skip.length){
      Atomics.add(b.changes,0,1)
      this.onUpdate(fresh,hidden)
    }
  }
}
module.exports={Maintenance,count,install,maxWorkers}
