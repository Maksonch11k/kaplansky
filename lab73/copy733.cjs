'use strict'
// Replay against a private copy only. Neither source file is opened for writing.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:sleep}=require('node:timers/promises')
const assert=require('node:assert/strict')
const {DatabaseSync,backup}=require('node:sqlite')
process.env.KAP_BANK_LIMIT='1' // obsolete, even when inherited from an old launcher
process.env.KAP_REDUCE_DEEP='1'
process.env.KAP_KNOWLEDGE_RAM='full'
const {createApp}=require('../server.cjs')
const {Store,version}=require('../store.cjs')
async function main(source){
 const folder=fs.mkdtempSync(path.join(os.tmpdir(),'kap-learning-copy-'))
 let app,store
 try{
  for(const name of ['runs.sqlite','knowledge.sqlite']){
   const db=new DatabaseSync(path.join(source,name),{readOnly:true})
   try{await backup(db,path.join(folder,name))}finally{db.close()}
  }
  const t=Date.now()
  store=new Store(folder,null,{history:true})
  const r=[...store.load().values()].find(x=>x.n===10&&x.m===10&&x.lazy72&&x.tasks.length)
  assert(r&&r.version===version)
  assert(!r.knowledgeLimit)
  r.status='paused';store.save(r)
  const k=store.bank.info()
  console.log({bootMs:Date.now()-t,engine:version.slice(0,12),id:r.id,tests:r.tests,done:r.done,
   systems:k.systems,pairs:k.pairs,imported:k.imported,ram:k.ram.records})
  assert(k.imported>0&&k.ram.full)
  assert.equal(k.ram.records,store.bank.db.prepare('select count(*) as n from live_facts').get().n)
  assert.equal(store.bank.db.prepare('PRAGMA integrity_check').get().integrity_check,'ok')
  await store.close();store=null
  app=await createApp({folder,port:0,history:true,ms:140})
  const j=app.jobs
  const w=Math.min(2,os.availableParallelism())
  const {id}=r
  j.command('resume',{id,workers:w,minWorkers:w})
  function check(){
    const {knowledge:k,reduction:m,run:x}=j.state(id)
    assert(!m.error,m.error)
    assert.notEqual(x.status,'error',x.reason)
    assert(!x.knowledgeLimit&&m.deep&&k.ram.full)
    assert.equal(k.ram.records,k.systems+k.pairs-m.covered)
    console.log(JSON.stringify({status:x.status,tests:x.tests-r.tests,pairs:k.pairs,uses:k.uses,
      ram:k.ram.records,sqlSearch:k.ram.sqlSearch,min:m.workers,pending:m.pending,reviewed:m.incoming,scan:m.scan}))
    return {x,k,m}
  }
  for(let i=0;i<60;i++){
    await sleep(1000)
    const a=check()
    if(a.x.tests>r.tests&&a.k.pairs>k.pairs&&a.m.incoming>0&&a.m.scan>0)break
  }
  j.command('pause',{id})
  for(let i=0;i<100&&j.state(id).run.status!=='paused';i++)await sleep(100)
  const a=check()
  assert.equal(a.x.status,'paused')
  assert(a.x.tests>r.tests&&a.k.pairs>k.pairs&&a.m.incoming>0&&a.m.scan>0)
  assert.equal(a.x.open,r.open)
  await app.close();app=null
  store=new Store(folder,null,{history:true})
  const saved=store.load().get(id)
  assert.equal(saved.tests,a.x.tests)
  assert.equal(saved.done,a.x.done)
  assert(!saved.knowledgeLimit)
  assert(store.bank.info().pairs>=a.k.pairs)
  console.log('Private copy resumed and saved successfully')
 }finally{
  if(app)await app.close()
  if(store)await store.close()
  for(const name of fs.readdirSync(folder)){
    const f=path.join(folder,name)
    if(fs.statSync(f).isFile())fs.unlinkSync(f)
  }
  fs.rmdirSync(folder)
 }
}
main(process.argv[2]).catch(e=>{console.error(e);process.exitCode=1})
