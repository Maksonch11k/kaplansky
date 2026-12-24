'use strict'
process.env.KAP_ENUMERATE='1' // exercise the real queue even for previously proved dimensions
// Simulate pressure signals without consuming RAM. Run a real pool and
// restore the saved SQLite queue after both retirement and automatic pause.
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:delay}=require('node:timers/promises')
const {createApp}=require('../server.cjs')
const resources=require('../resources.cjs')
const {limits}=require('../jobs.cjs')
async function run(){
 const folder=fs.mkdtempSync(path.join(os.tmpdir(),'kap-memory-test-'))
 const saved=resources.pressure
 let app
 try{
  const until=async f=>{
    const stop=Date.now()+25000
    do{
      const r=app.jobs.state().run
      if(r?.status==='error')throw Error(r.reason)
      if(f(r))return r
      await delay(25)
    }while(Date.now()<stop)
    throw Error('Memory test timeout')
  }
  app=await createApp({port:0,folder,ms:60})
  const workers=Math.min(2,limits.maxWorkers,resources.admit(2))
  assert(workers>=1,'Need memory for one worker')
  const {id}=app.jobs.start({n:5,m:12,workers})
  const before=await until(r=>r.tests>0&&app.jobs.active?.pool.length===workers)
  if(workers>1){
    resources.pressure=()=> 'reduce'
    app.jobs.active.memoryTick=0
    const a=await until(r=>r.workers===1&&r.status==='running')
    assert(a.tests>=before.tests&&a.memoryNote)
    assert.equal(app.jobs.active.pool.length,1)
    await until(r=>r.tests>a.tests)
  }
  resources.pressure=()=> 'pause'
  app.jobs.active.memoryTick=0
  const p=await until(r=>r.status==='paused')
  assert(p.reason&&p.tests>=before.tests)
  await app.close();app=null
  resources.pressure=saved
  app=await createApp({port:0,folder,ms:60})
  assert.equal(app.jobs.state(id).run.tests,p.tests)
  app.jobs.command('resume',{id,workers:1})
  const b=await until(r=>r.status==='running'&&r.tests>p.tests)
  app.jobs.command('pause',{id})
  await until(r=>r.status==='paused')
  console.log({initialWorkers:workers,before:before.tests,paused:p.tests,resumed:b.tests})
 }finally{
  resources.pressure=saved
  if(app)await app.close()
  for(const name of fs.readdirSync(folder))if(fs.statSync(path.join(folder,name)).isFile())fs.unlinkSync(path.join(folder,name))
  fs.rmdirSync(folder)
 }
}
run().catch(e=>{console.error(e);process.exitCode=1})
