'use strict'
// Execute the actual bundled scripts in an isolated JS context, with worker_threads
// implementing the browser Worker message contract. No server, browser or network.
const fs=require('node:fs'),vm=require('node:vm')
const {Worker}=require('node:worker_threads')
const {webcrypto}=require('node:crypto')
const assert=require('node:assert/strict')
const page=fs.readFileSync(process.argv[2]||require('node:path').join(__dirname,'..','Kaplansky_Turbo.html'),'utf8')
const scripts=Array.from(page.matchAll(/<script>([\s\S]*?)<\/script>/g),m=>m[1])
assert.equal(scripts.length,2)
assert.ok(page.includes("connect-src 'none'")&&!page.includes('fetch('))
new vm.Script(scripts[1])
class LocalBlob{constructor(parts){this.text=parts.join('')}}
const workers=new Set()
class LocalWorker{
  constructor(text){
    const prelude="const {parentPort:port}=require('node:worker_threads');global.self=global;self.postMessage=x=>port.postMessage(x);port.on('message',x=>self.onmessage({data:x}));\n"
    // A real browser worker has no Node backend. Ignore native server settings.
    const w=this.worker=new Worker(prelude+text,{eval:true,env:{...process.env,KAP_JS:'1'}})
    workers.add(w)
    w.on('exit',()=>workers.delete(w))
  }
  addEventListener(type,fn,{once}){
    this.worker[once?'once':'on'](type,data=>fn(type==='message'?{data}:{error:data}))
  }
  postMessage(x){this.worker.postMessage(x)}
  terminate(){this.worker.terminate()}
}
const box={Worker:LocalWorker,URL:{createObjectURL:blob=>blob.text},Blob:LocalBlob,URLSearchParams,
 navigator:{hardwareConcurrency:3},document:{getElementById:()=>({addEventListener(){}})},
 addEventListener(){},crypto:webcrypto,TextEncoder,performance,structuredClone,setTimeout,clearTimeout,console}
vm.runInNewContext(scripts[0],box)
const request=box.kaplanskyRequest
async function waitFor(f) {
  const end=Date.now()+20000
  while(Date.now()<end) {
    const s=await request('/api/state')
    if(s.run.status==='error')throw Error(s.run.reason)
    if(f(s))return s.run
    await new Promise(r=>setTimeout(r,25))
  }
  throw Error('Timed out')
}
async function run(){
  const init=await request('/api/state')
  assert.ok(init.seed>=4821)
  assert.ok(init.warning.includes('памяти'))
  for(const [n,m,total] of [[10,6,4],[10,10,7],[40,40,37],[1000,1000,997]]){
    const est=await request('/api/estimate?n='+n+'&m='+m)
    assert(est.lazy72&&est.frontier72)
    assert.equal(est.total,total)
  }
  const small=await request('/api/start',{n:6,m:8,workers:2})
  assert.equal(small.run.status,'excluded')
  assert.match(small.run.reason,/1\.4/)
  assert.equal(small.run.tests,0)
  const long=await request('/api/start',{n:6,m:10,workers:2})
  const id=long.run.id
  await waitFor(s=>s.run.tests>0&&s.run.frontier72&&s.run.stats.pathSteps72>0&&s.run.stats.pairTests>0)
  await request('/api/pause',{id})
  const pause=await waitFor(s=>!s.activeId)
  assert.equal(pause.status,'paused')
  await request('/api/resume',{id,workers:1})
  await waitFor(s=>s.run.tests>pause.tests)
  await request('/api/stop',{id})
  assert.equal((await waitFor(s=>!s.activeId)).status,'stopped')
  await request('/api/start',{n:4,m:6,workers:2})
  const r=await waitFor(s=>!s.activeId)
  assert.equal(r.status,'excluded')
  assert.equal(r.tests,0)
  assert.match(r.reason,/1\.4/)
  const cached=await request('/api/start',{n:5,m:4})
  assert.equal(cached.run.status,'excluded')
  assert.equal(cached.run.tests,0)
  assert.match(cached.run.reason,/1\.4/)
  console.log('Offline HTML passed.',init.seed,'verified presentations, pause/resume, small support bounds.')
}
run().catch(e=>{console.error(e);process.exitCode=1}).finally(()=>{for(const w of workers)w.terminate()})
