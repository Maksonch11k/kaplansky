'use strict'
// A deliberately limited initial admission must not strand a worker
// once memory is available. Preserve the reserve, cooldown and user cap.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:delay}=require('node:timers/promises')
const assert=require('node:assert/strict')
const {createApp}=require('../server.cjs')
const resources=require('../resources.cjs')
const {limits}=require('../jobs.cjs')
async function test(){
 const {admit,pressure}=resources
 if(limits.maxWorkers<2||admit(2)<2)return console.log('Need room for two workers to exercise recovery')
 const folder=fs.mkdtempSync(path.join(os.tmpdir(),'kap-reserve73-'))
 let app
 try{
  app=await createApp({port:0,folder,history:false,ms:60,minWorkers:0})
  const jobs=app.jobs
  const wait=async ready=>{
    const stop=Date.now()+25000
    do{
      const r=jobs.state().run
      if(r.status==='error')throw Error(r.reason)
      if(ready(r))return r
      await delay(25)
    }while(Date.now()<stop)
    throw Error('Worker recovery timeout')
  }
  resources.admit=count=>count===2?1:0
  const {id}=jobs.start({n:12,m:12,workers:2})
  const a=await wait(r=>r.tests>0&&r.workers===1)
  assert(a.memoryNote&&jobs.active.r.lazy72)
  assert.equal(jobs.active.requestedWorkers,2)
  const check=()=>{
    jobs.active.growAt=jobs.active.memoryTick=0
  }
  check()
  await wait(r=>r.tests>a.tests&&jobs.active.memoryTick>0)
  assert.equal(jobs.active.r.workers,1)
  resources.admit=admit
  check()
  const b=await wait(r=>r.workers===2&&jobs.active.pool.length===2)
  assert(!b.memoryNote)
  resources.pressure=()=> 'reduce'
  jobs.active.memoryTick=0
  await wait(r=>r.workers===1)
  assert(jobs.active.growAt>performance.now()+15000)
  resources.pressure=pressure
  check()
  await wait(r=>r.workers===2&&r.tests>b.tests)
  jobs.command('pause',{id})
  const c=await wait(r=>r.status==='paused')
  jobs.command('resume',{id,workers:1})
  await wait(r=>r.tests>c.tests)
  check()
  await wait(r=>jobs.active.memoryTick>0)
  assert.equal(jobs.active.requestedWorkers,1)
  assert.equal(jobs.active.r.workers,1)
  jobs.command('pause',{id})
  await wait(r=>r.status==='paused')
  console.log('Worker reserve, recovery, cooldown and explicit lower cap OK')
 }finally{
  resources.admit=admit
  resources.pressure=pressure
  if(app)await app.close()
  for(const name of fs.readdirSync(folder)){
    const file=path.join(folder,name)
    if(fs.statSync(file).isFile())fs.unlinkSync(file)
  }
  fs.rmdirSync(folder)
 }
}
test().catch(e=>{console.error(e);process.exitCode=1})

