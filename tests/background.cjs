'use strict'
process.env.KAP_ENUMERATE='1' // exercise the real queue even for previously proved dimensions
// A short real run on a private state, including live reconfiguration.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:delay}=require('node:timers/promises')
const assert=require('node:assert/strict')
const {createApp}=require('../server.cjs')
const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-mini-live-'))
let app
async function test(){
  const n=Math.min(2,os.availableParallelism())
  app=await createApp({folder:tmp,minWorkers:n,port:0,ms:100,history:false})
  const url='http://127.0.0.1:'+app.port+'/api/'
  const state=async()=>await(await fetch(url+'state')).json()
  const token=(await state()).token
  async function post(name,data,status=200){
    const res=await fetch(url+name,{method:'POST',headers:{'x-run-token':token,'content-type':'application/json'},body:JSON.stringify(data)})
    const body=await res.json()
    assert.equal(res.status,status,body.error);return body
  }
  async function wait(f){
    const end=Date.now()+45000
    while(Date.now()<end){
      const x=await state()
      if(x.reduction.error||x.run?.status==='error')throw Error(x.reduction.error||x.run.reason)
      if(f(x))return x
      await delay(50)
    }
    const x=await state()
    throw Error('timeout '+JSON.stringify([x.run?.status,x.run?.reason,x.run?.tests,x.reduction]))
  }
  await post('reduce',{minWorkers:-1},400)
  await post('reduce',{minWorkers:1.5},400)
  const init=await wait(x=>x.reduction.archive>=128&&x.reduction.workers===n)
  assert.equal(init.runs.length,0)
  const id=(await post('start',{n:5,m:12,workers:1,minWorkers:n})).run.id
  let r=await wait(x=>x.run.tests>500&&x.reduction.incoming>0)
  assert.equal(r.run.workers,1)
  await post('pause',{id})
  const paused=await wait(x=>x.run.status==='paused')
  const later=await wait(x=>x.reduction.inspected>paused.reduction.inspected)
  assert.equal(later.run.tests,paused.run.tests)
  const off=await post('reduce',{minWorkers:0})
  assert.equal(off.reduction.state,'off')
  const active=await post('resume',{id,workers:1,minWorkers:1})
  assert.equal(active.reduction.requested,1)
  await wait(x=>x.run.tests>paused.run.tests)
  await post('pause',{id})
  const end=await wait(x=>x.run.status==='paused')
  const report=await (await fetch(url+'experience')).json()
  assert(report.reduction.incoming>0)
  console.log('Search, incoming conflicts, live resize and pause OK',end.run.tests,end.reduction)
  await app.close();app=null
  app=await createApp({folder:tmp,minWorkers:0,port:0,history:false})
  const a=app.jobs.state()
  assert.equal(a.run.tests,end.run.tests)
  assert(a.reduction.archive>=end.reduction.archive)
  assert.equal(a.reduction.state,'off')
}
test().catch(e=>{console.error(e);process.exitCode=1}).finally(async()=>{
  if(app)await app.close()
  for(const name of fs.readdirSync(tmp))fs.unlinkSync(path.join(tmp,name))
  fs.rmdirSync(tmp)
})
