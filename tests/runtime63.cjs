'use strict'
const {test}=require('node:test')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
process.env.KAP_ENUMERATE='1' // exercise small exhaustive intervals
const {Store}=require('../store.cjs')
const {Jobs,limits}=require('../jobs.cjs')
const {slice,inventory,enumerateRange}=require('../engine/turbo.cjs')
const {checkTask}=require('../parts.cjs')
const resources=require('../resources.cjs')
const {Hot}=require('../transfer/hot.cjs')

// A controllable mailbox lets us interleave real slices, planner replies,
// reads, and a simulated crash at exact boundaries, without timing races.
class Queue extends Jobs {
  launch(data,reply){
    return {data,reply,postMessage(msg){this.inbox=msg},terminate(){}}
  }
}
function setup(t){
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap-runtime63-'))
  let jobs
  t.after(async()=>{try{await jobs?.close()}finally{fs.rmSync(dir,{recursive:true,force:true})}})
  return ()=>{
    const store=new Store(dir)
    jobs=new Queue(store)
    return {jobs,store}
  }
}
function start(jobs,n,m,workers){
  const {id}=jobs.start({n,m,workers})
  const {ordered,chosen}=inventory(n,m)
  const planner=jobs.active.planner
  planner.reply({ordered,total:Number(chosen)})
  const {first,count}=planner.inbox
  const list=[]
  enumerateRange(n,m,first,count,E=>list.push(E))
  planner.reply({list,after:null,end:list.length<count})
  return id
}
function result(w,n,m,budget,pending=[]){
  const {index,edges,key,cursor,until}=w.worker.inbox.tasks[0]
  const summary={},candidates=[]
  const z=slice(n,m,edges,cursor,budget,{js:n===3,local:true,until,parallel:true,summary,onOpen:E=>candidates.push(E)})
  return {index,key,...z,...summary,candidates,pending,rules:[],saved:[],usage:[],from:{},hits:0,cross:0,avoided:0}
}
const enough=count=>limits.maxWorkers>=count&&resources.admit(count)>=count
const conflict1=JSON.stringify([5,0,1,0,1,0,1,1,0])
const conflict2=JSON.stringify([5,0,1,1,0,0,1,0,1])

test('reserve roots, dispatch before sync, batch unique pending keys, replay only uncommitted slices',{skip:!enough(3)},async t=>{
  const open=setup(t)
  const {jobs,store}=open()
  const id=start(jobs,5,12,3)
  const {pool,r}=jobs.active
  assert.equal(pool.length,3)
  const reserved=pool.flatMap(w=>w.batch.map(x=>x.task.index))
  assert.equal(new Set(reserved).size,reserved.length)
  assert(reserved.length<=r.tasks.length-3)
  const before=store.generation
  for(const [w,pending] of [[pool[2],[conflict1,conflict1]],[pool[0],[conflict1,conflict2]]]){
    const prev=w.worker.inbox
    w.worker.reply({batch:[result(w,5,12,1,pending)]})
    assert.notEqual(w.worker.inbox,prev)
    assert.equal(store.generation,before)
  }
  // A prefetch replying between receive() and the next checkpoint must
  // be committed together with the slices that triggered it.
  const planner=jobs.active.planner
  const {first,count}=planner.inbox
  assert.equal(first,r.generated)
  const list=[]
  enumerateRange(5,12,first,count,E=>list.push(E))
  planner.reply({list,after:null,end:false})
  assert.equal(store.generation,before)
  const published=jobs.state(id).run
  assert.equal(published.generated,first+list.length)
  assert.equal(store.generation,before+1)
  assert.equal(store.bank.pendingCount,2)
  const durable=store.load().get(id)
  assert.equal(durable.tests,published.tests)
  assert.equal(durable.done,published.done)
  assert.equal(durable.generated,durable.done+durable.tasks.length)
  for(const task of durable.tasks)checkTask(task)
  const w=pool[1]
  w.worker.reply({batch:[result(w,5,12,1)]})
  assert(r.tests>published.tests)
  jobs.stopPool() // crash before the next checkpoint, no graceful flush
  await jobs.close()
  const resumed=open()
  assert.equal(resumed.jobs.active.r.tests,durable.tests)
  assert.deepEqual(resumed.jobs.active.r.tasks,durable.tasks)
  assert.equal(resumed.store.bank.pendingCount,2)
  const next=resumed.jobs.active.pool[0]
  next.worker.reply({batch:[result(next,5,12,2)]})
  const resumedTests=resumed.jobs.active.r.tests
  assert(resumedTests>durable.tests)
  await resumed.jobs.close()
  const final=open()
  assert.equal(final.jobs.active.r.tests,resumedTests)
})

test('SQLite rollback leaves the attempted slice replayable and never promotes a conflict to a fact',{skip:!enough(1)},t=>{
  const {jobs,store}=setup(t)()
  const id=start(jobs,5,12,1),base=store.load().get(id)
  const w=jobs.active.pool[0]
  w.worker.reply({batch:[result(w,5,12,1,[conflict1])]})
  store.db.exec("CREATE TRIGGER reject_progress BEFORE INSERT ON runs WHEN json_extract(NEW.rec,'$.tests')>0 BEGIN SELECT raise(ABORT,'test rollback'); END")
  t.mock.method(console,'error',()=>{})
  const run=jobs.state(id).run
  assert.equal(run.status,'error')
  assert.match(run.reason,/test rollback/)
  assert.equal(run.tests,base.tests)
  assert.deepEqual(store.load().get(id).tasks,base.tasks)
  assert.equal(store.bank.pendingCount,1)
  assert.equal(store.bank.has.get(conflict1),undefined)
  store.db.exec('DROP TRIGGER reject_progress')
  jobs.command('resume',{id})
  const retry=jobs.active.pool[0]
  retry.worker.reply({batch:[result(retry,5,12,1,[conflict1])]})
  assert.equal(jobs.state(id).run.tests,base.tests+1)
  assert.equal(store.bank.pendingCount,1)
})

test('short tail requests and exact suffix splitting exhaust every serial DFS path once',{skip:!enough(3)},t=>{
  const {jobs,store}=setup(t)()
  // Native caches may change pruning. Use the deterministic JS reference
  // with one visit per call to compare the complete set of integer paths.
  const paths=new Set()
  let serial=0,index=0
  enumerateRange(3,10,0,4,E=>{
    let cursor=null
    do{
      paths.add(JSON.stringify([index,cursor?.path]))
      serial++
      cursor=slice(3,10,E,cursor,1,{local:true,js:true}).cursor
    }while(cursor)
    index++
  })
  assert.equal(serial,paths.size)
  const id=start(jobs,3,10,3)
  let split=false,early=false,steps=0
  while(jobs.active){
    const w=jobs.active.pool.filter(w=>w.task!==null).sort((a,b)=>a.root-b.root)[0]
    assert(w&&++steps<5000)
    if(w.worker.inbox.splitSoon)early=true
    const path=JSON.stringify([w.root,w.task.cursor?.path])
    const m=result(w,3,10,1)
    if(m.tests)assert(paths.delete(path),'duplicate or invalid DFS path '+path)
    w.worker.reply({batch:[m]})
    for(const task of jobs.active?.r.tasks||[]){
      if(task.parts.length>1)split=true
      checkTask(task)
    }
  }
  const done=store.load().get(id)
  assert(early);assert(split)
  assert.equal(paths.size,0)
  assert.equal(done.status,'excluded')
  assert.equal(done.done,4)
  assert.equal(done.tests,serial)
  assert.equal(done.tasks.length,0)
})

test('root cache checks width and version, lessons keep stable IDs on a score-only reorder',t=>{
  const {store}=setup(t)()
  const edges=[[0,1,0,1],[0,2,1,2],[0,3,2,0]]
  const run={id:'fixture',n:3,m:20,status:'paused',tasks:[],done:0,generated:0,total:null,tests:0,open:0,reuse:{saved:0}}
  store.save(run,[],[],{n:3,m:20,edges,maxFull:15,independent:true,wide:true})
  assert.equal(store.matchRoot(3,18,edges),'3×20')
  assert.equal(store.matchRoot(3,15,edges),null)
  assert.equal(store.matchRoot(3,20,edges),null)
  const hot=new Hot(store.bank.db)
  const keys=['[2,[[1]]]','[2,[[2]]]']
  for(const [i,key] of keys.entries())hot.best.set(key,{key,id:i,score:i+1})
  const first=hot.snapshot()
  hot.best.get(keys[0]).score=5
  hot.dirty=true;hot.next=0
  assert.equal(hot.snapshot(first.id),undefined)
  hot.hide(keys[1]);hot.next=0
  assert.deepEqual(hot.snapshot(first.id).keys,[keys[0]])
})

test('a stop requested mid-packet saves the original unstarted suffix and resets the flag on resume',{skip:!enough(1)},async t=>{
  const open=setup(t)
  const {jobs,store}=open()
  const id=start(jobs,5,12,1),w=jobs.active.pool[0]
  const flag=w.worker.data.signal
  assert.equal(Atomics.load(flag,0),0)
  assert(w.batch.length>1)
  const unstarted=structuredClone(w.batch.slice(1).map(x=>x.task))
  jobs.command('stop',{id})
  assert.equal(Atomics.load(flag,0),2)
  assert.equal(store.load().get(id).status,'stopping')
  w.worker.reply({batch:[result(w,5,12,1)]})
  const stopped=store.load().get(id)
  assert.equal(stopped.status,'stopped')
  assert.equal(jobs.active,null)
  for(const task of unstarted)assert.deepEqual(stopped.tasks.find(x=>x.index===task.index),task)
  jobs.command('resume',{id})
  assert.equal(Atomics.load(jobs.active.signal,0),0)
  assert.deepEqual(jobs.active.r.tasks,stopped.tasks)
  jobs.command('pause',{id})
  await jobs.close()
  const recovered=open()
  assert.equal(recovered.jobs.active,null)
  assert.equal(recovered.store.load().get(id).status,'paused')
})

test('coalesced usage keeps hit and cell totals for independent packets',{skip:!enough(1)},t=>{
  const {jobs,store}=setup(t)()
  const key='[2,[[1]]]'
  store.bank.apply('fixture',[[key,'failed','fixture']],[],[],false)
  const id=start(jobs,5,12,1)
  const w=jobs.active.pool[0]
  for(const [hits,cells] of [[5,7],[2,11]]){
    const row=result(w,5,12,1)
    row.usage=[[key,hits,cells,false]]
    w.worker.reply({batch:[row]})
  }
  assert.equal(jobs.active.buffer.usage.size,1)
  jobs.state(id)
  const row=store.bank.db.prepare('SELECT hits,cells FROM facts WHERE key=?').get(key)
  assert.deepEqual([row.hits,row.cells],[7,18])
})

test('PASSIVE checkpoint worker is lazy, preserves FULL and restores auto-checkpoint on failure',async t=>{
  const {store}=setup(t)()
  const {wal}=store
  const setting=(db,key)=>db.prepare('PRAGMA '+key).get()[key]
  const writers=[store.db,store.bank.db]
  const before=writers.map(db=>setting(db,'wal_autocheckpoint'))
  if(process.env.KAP_BACKGROUND_WAL==='0'){
    assert.equal(wal.info().mode,'off')
    return
  }
  assert.equal(wal.info().mode,'waiting')
  store.db.exec('CREATE TABLE payload(bytes BLOB);INSERT INTO payload VALUES(zeroblob(2500000))')
  t.mock.method(resources,'pressure',()=> 'ok')
  wal.poll()
  assert(wal.worker)
  const {once}=require('node:events')
  await once(wal.worker,'message')
  assert.equal(wal.info().mode,'background')
  assert(wal.info().runs.log>0)
  for(const db of writers){
    assert.equal(setting(db,'synchronous'),2)
    assert.equal(setting(db,'wal_autocheckpoint'),4096)
  }
  t.mock.method(console,'warn',()=>{})
  await wal.worker.terminate()
  assert.equal(wal.info().mode,'fallback')
  assert.deepEqual(writers.map(db=>setting(db,'wal_autocheckpoint')),before)
  assert.equal(store.db.prepare('SELECT length(bytes) AS n FROM payload').get().n,2500000)
})

test('kill after a FULL commit with a background checkpoint active and replay both WALs',
     {skip:process.env.KAP_BACKGROUND_WAL==='0',timeout:30000},async t=>{
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap-runtime-wal-'))
  const {spawn}=require('node:child_process')
  const {once}=require('node:events')
  const program=`
    const {Store,version}=require(process.argv[1])
    const resources=require(process.argv[2])
    const store=new Store(process.argv[3])
    resources.pressure=()=> 'ok'
    store.db.exec('CREATE TABLE payload(bytes BLOB);INSERT INTO payload VALUES(zeroblob(2500000))')
    store.wal.poll()
    store.wal.worker.once('message',()=>{
      if(store.wal.info().mode!=='background')throw Error('Missing checkpoint thread')
      const run={version,id:'crash',status:'paused',n:5,m:12,tests:1234,tasks:[],
                 total:null,generated:0,done:0,open:1,reuse:{saved:0}}
      store.save(run,[[[0,1,0,1]]],[],[],[],[],['raw-a','raw-b'])
      store.bank.stats.systems=10000
      const key='[2,[[1]]]'
      store.bank.apply('fixture',[[key,'failed','fixture']],[],[[key,7,9,false]],false,[],true)
      if(!store.bank.ratingDue)throw Error('Missing durable rating delta')
      process.send('durable')
    })
    setInterval(()=>{},1000)
  `
  const child=spawn(process.execPath,['-e',program,require.resolve('../store.cjs'),
    require.resolve('../resources.cjs'),dir],{cwd:dir,windowsHide:true,stdio:['ignore','ignore','inherit','ipc']})
  const exit=once(child,'exit')
  let store
  t.after(async()=>{
    if(child.exitCode===null&&child.signalCode===null)child.kill('SIGKILL')
    await exit
    if(store)await store.close()
    fs.rmSync(dir,{recursive:true,force:true})
  })
  const [message]=await Promise.race([once(child,'message'),exit])
  assert.equal(message,'durable')
  child.kill('SIGKILL')
  await exit
  for(const name of ['runs','knowledge'])assert(fs.statSync(path.join(dir,name+'.sqlite-wal')).size>0)
  store=new Store(dir)
  for(const db of [store.db,store.bank.db])
    assert.equal(db.prepare('PRAGMA integrity_check').get().integrity_check,'ok')
  assert.equal(store.load().get('crash').tests,1234)
  assert.deepEqual([...store.candidates('crash',1)],[[[0,1,0,1]]])
  assert.equal(store.bank.pendingCount,2)
  assert.deepEqual(store.bank.db.prepare('SELECT key FROM temp.pending_keys ORDER BY key').all().map(r=>r.key),['raw-a','raw-b'])
  store.bank.apply('fixture',[],[],[],false,['raw-a','raw-b'])
  assert.equal(store.bank.pendingCount,2)
  const rating=store.bank.db.prepare('SELECT hits,cells,score,us FROM facts WHERE key=?').get('[2,[[1]]]')
  assert.deepEqual([rating.hits,rating.cells,rating.score],[7,9,7*(100+rating.us)+9])
  assert.equal(store.bank.db.prepare('SELECT count(*) AS n FROM rating_delta').get().n,0)
})

test('deferred ranking survives a rollback and flushes once on pause',{skip:!enough(1)},t=>{
  const {jobs,store}=setup(t)()
  const bank=store.bank,key='[2,[[1]]]'
  bank.apply('fixture',[[key,'failed','fixture']],[],[],false)
  bank.stats.systems=10000
  const get=()=>bank.db.prepare('SELECT hits,cells,us,score FROM facts WHERE key=?').get(key)
  const id=start(jobs,5,12,1)
  for(const [hits,cells] of [[5,7],[2,11]]){
    const w=jobs.active.pool[0],row=result(w,5,12,1)
    row.usage=[[key,hits,cells,false]]
    w.worker.reply({batch:[row]})
    jobs.state(id)
  }
  assert.equal(get().score,0)
  assert.equal(bank.stats.uses,7)
  const rows=()=>bank.db.prepare('SELECT hits,cells FROM rating_delta').all().map(row=>[row.hits,row.cells])
  assert.deepEqual(rows(),[[7,18]])
  bank.db.exec("CREATE TRIGGER reject_score BEFORE UPDATE OF score ON facts BEGIN SELECT raise(ABORT,'rollback score'); END")
  assert.throws(()=>bank.flushRatings(),/rollback score/)
  assert.equal(get().score,0)
  assert.deepEqual(rows(),[[7,18]])
  bank.db.exec('DROP TRIGGER reject_score')
  jobs.command('pause',{id})
  const {hits,cells,us,score}=get()
  assert.deepEqual([hits,cells,score],[7,18,7*(100+us)+18])
  assert.deepEqual(rows(),[])
  assert.equal(bank.stats.uses,7)
  bank.leaders()
  assert.equal(get().score,score)
})

test('a search worker observes stop inside a slice and returns a resumable cursor',{timeout:15000},async t=>{
  const {Worker}=require('node:worker_threads')
  const {once}=require('node:events')
  const signal=new Int32Array(new SharedArrayBuffer(4))
  const n=5,m=12,edges=[]
  enumerateRange(n,m,0,24,E=>edges.push(E))
  // Select an interval with more than a single test on this backend.
  const index=edges.findIndex(E=>!slice(n,m,E,null,8,{local:true}).done)
  assert(index>=0)
  const task={index,edges:edges[index],key:0,cursor:null,until:null}
  const worker=new Worker(require.resolve('../worker.cjs'),{workerData:{
    role:'search',n,m,signal,ms:10000,maxMemo:100,learning:false,origin:'test'}})
  t.after(()=>worker.terminate())
  Atomics.store(signal,0,2)
  const reply=once(worker,'message')
  worker.postMessage({tasks:[task,{...task,index:index+1}],delta:[]})
  const [{batch}]=await reply
  assert.equal(batch.length,1)
  assert.equal(batch[0].tests,1)
  assert(batch[0].cursor)
  const more=slice(n,m,task.edges,batch[0].cursor,8,{local:true})
  assert(more.tests>0)
})

test('legacy FIFO migrates only in the inherited copy, keeps exact keys and restores the index after rollback',async t=>{
  const {DatabaseSync}=require('node:sqlite')
  const {Knowledge}=require('../transfer/knowledge.cjs')
  const {inherit}=require('../transfer/inherit.cjs')
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap63-pending-'))
  const prev=path.join(dir,'prior'),dest=path.join(dir,'copy')
  fs.mkdirSync(prev);fs.mkdirSync(dest)
  let bank,source
  t.after(()=>{bank?.close();source?.close();fs.rmSync(dir,{recursive:true,force:true})})
  const file=path.join(prev,'knowledge.sqlite')
  source=new DatabaseSync(file)
  source.exec(`CREATE TABLE reduce_pending(id INTEGER PRIMARY KEY,key TEXT UNIQUE,origin TEXT NOT NULL);
    INSERT INTO reduce_pending VALUES(2,'first','x'),(17,'second','y')`)
  source.close();source=null
  const legacy=db=>db.prepare('PRAGMA main.index_list(reduce_pending)').all().some(i=>i.origin==='u')
  const rows=db=>db.prepare('SELECT * FROM reduce_pending ORDER BY id').all().map(r=>[r.id,r.key,r.origin])
  bank=new Knowledge(prev)
  assert(legacy(bank.db))
  const prior=rows(bank.db)
  assert(await inherit(file,dest))
  assert(legacy(bank.db))
  assert.deepEqual(rows(bank.db),prior)
  bank.close()
  bank=new Knowledge(dest)
  const db=bank.db
  assert(!legacy(db))
  assert.deepEqual(rows(db),prior)
  assert.equal(bank.pendingCount,2)
  const keys=()=>db.prepare('SELECT key FROM temp.pending_keys ORDER BY key').all().map(r=>r.key)
  assert.deepEqual(keys(),['first','second'])
  const push=(...values)=>bank.apply('z',[],[],[],false,values)
  // Trailing bytes, case and scope are all significant.
  push('first','FIRST','first ','first ',conflict1,conflict2,conflict2)
  assert.equal(bank.pendingCount,6)
  assert.equal(keys().length,6)
  const before=rows(db),beforeKeys=keys()
  db.exec("BEGIN IMMEDIATE; DELETE FROM reduce_pending WHERE id=2")
  assert.equal(bank.enqueue.run('first','new').changes,1)
  assert.equal(bank.enqueue.run('new','new').changes,1)
  db.exec('ROLLBACK')
  assert.deepEqual(rows(db),before)
  assert.deepEqual(keys(),beforeKeys)
  db.exec("CREATE TEMP TRIGGER fail_queue BEFORE INSERT ON reduce_pending WHEN NEW.key='fail' BEGIN SELECT RAISE(ABORT,'rollback FIFO'); END")
  assert.throws(()=>push('fresh','fail'),/rollback FIFO/)
  assert.equal(bank.pendingCount,6)
  assert.deepEqual(keys(),beforeKeys)
  db.exec('DROP TRIGGER fail_queue')
  push('fresh','first')
  assert.equal(bank.pendingCount,7)
  const finalRows=rows(db)
  bank.close()
  bank=new Knowledge(dest)
  assert.deepEqual(rows(bank.db),finalRows)
  push('fresh','first','another')
  assert.equal(bank.pendingCount,8)
  assert.equal(bank.db.prepare('SELECT count(*) AS n FROM temp.pending_keys').get().n,8)
})

test('only active searches limit verification batches, paused scans retain full throughput',t=>{
  const {jobs,store}=setup(t)()
  const {Maintenance}=require('../transfer/maintenance.cjs')
  const insert=store.bank.db.prepare('INSERT INTO facts(key,kind,reason,origin,digest,tag,scope,us) VALUES(?,0,?,?,?,?,0,1)')
  store.bank.db.exec('BEGIN IMMEDIATE')
  for(let i=0;i<800;i++)insert.run('test-'+i,'failed','synthetic','invalid',i)
  store.bank.db.exec('COMMIT')
  const take=pool=>{pool.tick=1;return pool.take(4).rows.length}
  const pool=jobs.reduction
  assert.equal(take(pool),768)
  jobs.active={r:{status:'running'}}
  try{
    assert.equal(take(pool),384)
    jobs.active.r.status='pausing'
    assert.equal(take(pool),768)
    const explicit=new Maintenance(store,{workers:0,batch:123,searching:()=>true})
    assert.equal(take(explicit),492)
    return explicit.close()
  }finally{jobs.active=null}
})

test('overlap an early checkpoint only after the whole pool refills, keep published progress and pause durable',{skip:!enough(3)},async t=>{
  const open=setup(t)
  const {jobs,store}=open()
  const id=start(jobs,5,12,3)
  const {pool,r}=jobs.active
  const before=store.generation
  const send=(w,keys=[])=>w.worker.reply({batch:[result(w,5,12,1,keys)]})
  // Start three real slices, then model another 240 ms round by
  // aging the active timestamps without depending on wall-clock races.
  for(const w of pool)send(w,[conflict1])
  assert.equal(store.generation,before)
  jobs.active.buffer.began-=240
  for(const w of pool)w.dispatched-=240
  send(pool[0],[conflict2]);send(pool[1])
  assert.equal(store.generation,before)
  send(pool[2])
  assert.equal(store.generation,before+1)
  assert.equal(store.bank.pendingCount,2)
  assert.equal(store.load().get(id).tests,r.tests)
  assert(!jobs.active.buffer)
  send(pool[0])
  assert(jobs.active.buffer)
  const published=jobs.state(id).run
  assert.equal(store.load().get(id).tests,published.tests)
  send(pool[1])
  jobs.command('pause',{id})
  for(const w of pool)if(w.task!==null)send(w)
  assert.equal(jobs.active,null)
  const saved=store.load().get(id)
  assert.equal(saved.status,'paused')
  assert.equal(saved.tests,r.tests)
  assert(saved.tests>published.tests)
  await jobs.close()
  const resumed=open()
  assert.equal(resumed.jobs.runs.get(id).tests,saved.tests)
  assert.deepEqual(resumed.jobs.runs.get(id).tasks,saved.tasks)
})
