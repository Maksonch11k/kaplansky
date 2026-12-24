'use strict'
process.env.KAP_ENUMERATE='1' // exercise the real queue even for previously proved dimensions
const {test}=require('node:test')
const assert=require('node:assert/strict')
const fs=require('node:fs')
const os=require('node:os')
const path=require('node:path')
const {spawn}=require('node:child_process')
const {setTimeout:delay}=require('node:timers/promises')
const {once}=require('node:events')
const {stage,owner,mirror,checkSnapshot,prepareBackup}=require('../local_runtime.cjs')
const {version}=require('../store.cjs')

test('survive source loss, resume after a crash, mirror on reconnect',{timeout:90000},async t=>{
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap-resilience-'))
  let child
  const stop=async()=>{
    if(!child||child.exitCode!==null||child.signalCode!==null)return
    const exited=once(child,'exit')
    child.kill('SIGKILL')
    await exited
  }
  t.after(async()=>{await stop();fs.rmSync(dir,{recursive:true,force:true})})
  const src=stage(path.join(__dirname,'..'),path.join(dir,'source'))
  const runtime=stage(src,path.join(dir,'runtime'))
  assert.equal(require(path.join(runtime,'store.cjs')).version,version)
  assert.equal(stage(src,path.join(dir,'runtime')),runtime)
  const folder=path.join(dir,'data')
  const lock=owner(folder)
  try{assert.throws(()=>owner(folder),/owns this queue/)}finally{lock.close()}
  owner(folder).close()
  const local=path.join(dir,'backup','last.sqlite')
  const share=path.join(dir,'wsl')
  const remote=path.join(share,'last.sqlite')
  prepareBackup(folder,local,remote)
  fs.renameSync(src,src+'.offline')
  let base,token
  async function get(){
    const r=await fetch(base+'api/state')
    assert.equal(r.status,200)
    const s=await r.json()
    token=s.token
    if(s.run?.status==='error')throw Error(s.run.reason)
    return s.run
  }
  async function start(){
    child=spawn(process.execPath,[path.join(runtime,'server.cjs'),'--state',folder,
        '--port','0','--backup',local],{cwd:runtime,windowsHide:true,stdio:['ignore','pipe','pipe']})
    let log=''
    child.stderr.on('data',d=>{log+=d})
    child.stdout.on('data',d=>{log+=d})
    const end=Date.now()+15000
    while(Date.now()<end){
      const m=/http:\/\/127\.0\.0\.1:\d+\//.exec(log)
      if(m){base=m[0];return get()}
      if(child.exitCode!==null)break
      await delay(50)
    }
    throw Error('server startup '+log)
  }
  async function post(name,payload){
    const res=await fetch(base+'api/'+name,{method:'POST',
      headers:{'content-type':'application/json','x-run-token':token},body:JSON.stringify(payload)})
    assert.equal(res.status,200,await res.text())
  }
  async function until(f){
    let r
    for(let i=0;i<200;i++){
      r=await get()
      if(f(r))return r
      await delay(50)
    }
    throw Error('state timed out '+JSON.stringify({status:r?.status,tests:r?.tests,reason:r?.reason}))
  }
  await start()
  assert.equal((await fetch(base+'app.js')).status,200)
  await post('start',{n:4,m:15,workers:1})
  const a=await until(r=>r.tests>=1000)
  await stop()
  const b=await start()
  assert.equal(a.id,b.id);assert.ok(b.tests>=a.tests)
  const c=await until(r=>r.tests>b.tests)
  await post('pause',{id:a.id})
  const d=await until(r=>r.status==='paused')
  for(let i=0;i<80&&!fs.existsSync(local);i++)await delay(50)
  assert.equal(checkSnapshot(local),1)
  await stop()
  fs.writeFileSync(share,'test: source offline')
  const copy=mirror(local,remote)
  assert.equal(await copy(),false)
  assert.equal(checkSnapshot(local),1)
  fs.unlinkSync(share)
  assert.equal(await copy(),true)
  assert.equal(checkSnapshot(remote),1)
  const recovered=path.join(dir,'restored','last.sqlite')
  prepareBackup(path.join(dir,'fresh'),recovered,remote)
  assert.equal(checkSnapshot(recovered),1)
  const e=await start()
  assert.equal(e.status,'paused');assert.equal(e.tests,d.tests)
  console.log('Persisted before kill / restored / resumed / paused:',a.tests,b.tests,c.tests,d.tests)
})
