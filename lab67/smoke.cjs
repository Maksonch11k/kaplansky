'use strict'
// This laboratory exercises the pre-7.1 traversal explicitly.
process.env.KAP_TREE7='0'
// Exercise the staged runtime used by Windows, including actual worker
// threads and a checkpoint in a disposable SQLite directory.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:sleep}=require('node:timers/promises')
const assert=require('node:assert/strict')
async function test(temp){
  const source=path.resolve(__dirname,'..')
  const root=require('../local_runtime.cjs').stage(source,path.join(temp,'runtime'))
  const {createApp}=require(path.join(root,'server.cjs'))
  assert.equal(require(path.join(root,'store.cjs')).version,require('../store.cjs').version)
  const create=()=>createApp({port:0,folder:path.join(temp,'state'),history:false,ms:60})
  let app,token
  const url=()=> 'http://127.0.0.1:'+app.port
  async function api(op='state',body){
    const res=await fetch(url()+'/api/'+op,body?{method:'POST',
      headers:{'content-type':'application/json','x-run-token':token},body:JSON.stringify(body)}:{})
    const data=await res.json()
    assert(res.ok,JSON.stringify(data).slice(0,200))
    assert.equal(data.backend,'native')
    assert(data.iso66&&data.dense67)
    token=data.token
    return data.run
  }
  async function wait(fn){
    for(let i=0;i<200;++i){
      const run=await api()
      if(fn(run))return run
      await sleep(50)
    }
    const last=await api()
    throw Error('Timed out '+JSON.stringify([last.status,last.reason,last.tests,last.stats.byDifference]))
  }
  try{
    app=await create()
    assert.match(await (await fetch(url())).text(),/Turbo 7/)
    await api()
    const estimate=await (await fetch(url()+'/api/estimate?n=10&m=10')).json()
    assert.equal(estimate.total,425)
    assert.equal(estimate.cores,76311)
    assert(estimate.dense67)
    const {id}=await api('start',{n:10,m:10,workers:2})
    await wait(r=>r.tests>4096&&r.dense67&&r.total===425&&r.preview.length>0&&r.stats.byDifference>0)
    await api('pause',{id})
    const saved=await wait(r=>r.status==='paused')
    assert(saved.dense67&&saved.denseKey)
    assert.equal(saved.total,425)
    await app.close()
    app=await create()
    const restored=await api()
    assert.deepEqual([restored.id,restored.status,restored.tests,restored.generated,restored.stats.byDifference],
                     [saved.id,'paused',saved.tests,saved.generated,saved.stats.byDifference])
    await api('resume',{id,workers:1})
    const next=await wait(r=>r.tests>restored.tests)
    await api('pause',{id})
    await wait(r=>r.status==='paused')
    console.log({platform:process.platform,saved:saved.tests,resumed:next.tests,byDifference:saved.stats.byDifference})
  }finally{await app?.close()}
}
// Windows keeps the staged DLL locked until the process exits.
if(process.argv[2]==='--child'){
  test(process.argv[3]).catch(e=>{console.error(e);process.exitCode=1})
}else{
  const temp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-smoke67-'))
  try{
    require('node:child_process').execFileSync(process.execPath,[__filename,'--child',temp],
      {stdio:'inherit',windowsHide:true})
  }finally{
    assert.equal(path.dirname(fs.realpathSync(temp)),fs.realpathSync(os.tmpdir()))
    assert.match(path.basename(temp),/^kap-smoke67-[a-zA-Z0-9]+$/)
    fs.rmSync(temp,{recursive:true,force:true,maxRetries:5})
  }
}
