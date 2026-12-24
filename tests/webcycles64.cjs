'use strict'
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:delay}=require('node:timers/promises')
const {stage}=require('../local_runtime.cjs')
const {createApp}=require('../server.cjs')
const {executable}=require('../cycles/build.cjs')
const {templates}=require('../cycles/run.cjs')

async function test(){
  const root=fs.mkdtempSync(path.join(os.tmpdir(),'kap-webcycles-'))
  let app,base,token
  try{
    const staged=stage(path.join(__dirname,'..'),path.join(root,'stage'))
    const {CycleRun}=require(path.join(staged,'cycles/web.cjs'))
    const stagedExe=require(path.join(staged,'cycles/build.cjs')).executable
    const limits={maxWorkers:64,maxCells:16384,maxSide:512}
    assert.deepEqual(new CycleRun(limits).state().sizes.length,fs.existsSync(executable)?22:0)
    if(!fs.existsSync(executable))throw Error('Build cycles first')
    const start=async()=>{
      app=await createApp({port:0,folder:path.join(root,'state'),history:false,minWorkers:0})
      base='http://127.0.0.1:'+app.port+'/api/'
      const s=await get('state')
      token=s.token
      return s
    }
    const get=async route=>await (await fetch(base+route)).json()
    const post=async(route,body,status=200,auth=token)=>{
      const r=await fetch(base+route,{method:'POST',headers:{'Content-Type':'application/json','X-Run-Token':auth},body:JSON.stringify(body)})
      const result=await r.json()
      assert.equal(r.status,status,JSON.stringify(result))
      return result
    }
    const wait=async ready=>{
      for(let i=0;i<200;i++){
        const s=await get('state')
        if(ready(s))return s
        await delay(25)
      }
      throw Error('Run timeout')
    }
    const first=await start()
    const max=Math.min(first.limits.maxWorkers,32)
    assert.equal(first.cycles.max,max)
    for(const [n,m] of first.cycles.sizes)assert(templates(n,m))
    const sample={n:14,m:3,workers:1}
    await post('cycles',sample,403,'incorrect')
    for(const body of [{n:4,m:13,workers:1},{...sample,m:'3'},{...sample,n:43},{...sample,limit:1},
      {...sample,workers:max+1},{...sample,workers:1.5},{...sample,workers:0}])await post('cycles',body,400)
    for(const workers of new Set([1,Math.min(max,2)])){
      const {run}=await post('cycles',{...sample,workers})
      const s=await wait(s=>s.cycles.run?.result)
      const r=s.cycles.run
      assert.equal(r.id,run.id)
      assert.equal(r.result.status,'excluded')
      assert.equal(r.result.transposed,true)
      assert.deepEqual(r.result.requested,{...sample,workers})
      assert.equal(r.result.n,3);assert.equal(r.result.m,14)
      assert.deepEqual(await get('cycles.json?id='+r.id),r.result)
      assert.deepEqual(s.runs,first.runs)
      assert.equal(s.activeId,null)
    }
    const long={n:3,m:42,workers:1}
    const {run}=await post('cycles',long)
    await post('cycles',sample,409)
    await post('start',sample,409)
    await post('resume',{id:'missing'},409)
    await post('cycles-cancel',{id:'stale'},409)
    await post('cycles-cancel',{id:run.id},403,'bad')
    await post('cycles-cancel',{id:run.id})
    const stopped=await wait(s=>s.cycles.run.result)
    assert.equal(stopped.cycles.run.result.status,'unknown')
    assert.equal(stopped.cycles.run.result.reason,'cancelled')
    const orig=await post('start',{n:6,m:10,workers:1})
    assert(orig.activeId)
    await post('cycles',sample,409)
    await post('pause',{id:orig.activeId})
    const paused=await wait(s=>!s.activeId)
    assert.equal(paused.run.status,'paused')
    await post('cycles',long)
    await delay(150)
    await app.close()
    const after=await start()
    assert.equal(after.cycles.run,null)
    assert.equal(after.run.id,orig.activeId)
    assert.equal(after.run.status,'paused')
    assert.equal(after.run.tests,paused.run.tests)
    const local=new CycleRun(limits)
    fs.unlinkSync(stagedExe)
    local.start(sample,assert.fail)
    await local.done
    assert.equal(local.run.result.status,'unknown')
    assert.equal(new CycleRun(limits).state().sizes.length,0)
    if(process.platform!=='win32'){
      const json=JSON.stringify({status:'excluded',n:3,m:14,templates:3,closed:3,paused:false,open:0,checks:1})
      for(const [text,code] of [['not JSON',0],[json.replace('"closed":3','"closed":2'),0],[json,1]]){
        fs.writeFileSync(stagedExe,"#!/bin/sh\necho '"+text+"'\nexit "+code+"\n",{mode:0o755})
        local.start(sample,assert.fail)
        await local.done
        assert.equal(local.run.result.status,'unknown')
      }
    }
    console.log('cycles HTTP, stage, cancellation and restart OK')
  }finally{
    await app?.close()
    fs.rmSync(root,{recursive:true,force:true})
  }
}
test().catch(e=>{console.error(e);process.exitCode=1})
