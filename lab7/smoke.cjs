'use strict'
process.env.KAP_TREE7='1' // Exercise the archived matrix traversal.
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
      if(run.status==="error")throw Error(run.reason)
      if(fn(run))return run
      await sleep(50)
    }
    const last=await api()
    throw Error('Timed out '+JSON.stringify([last.status,last.reason,last.tests,last.stats.pairTests]))
  }
  try{
    app=await create()
    assert.match(await (await fetch(url())).text(),/Turbo 7/)
    await api()
    const estimate=await (await fetch(url()+'/api/estimate?n=1000&m=1000')).json()
    assert.equal(estimate.total,64)
    assert.equal(estimate.lo,124875)
    assert.equal(estimate.hi,250000)
    assert(estimate.tree7)
    const transpose=await (await fetch(url()+'/api/estimate?n=1000&m=17')).json()
    assert(transpose.tree7&&transpose.transposed)
    const bad=await fetch(url()+'/api/estimate?n=1001&m=1000')
    assert.equal(bad.status,400)
    assert(estimate.dense67)
    const n=Number(process.env.KAP_TEST_SIZE||1000),total=n===10?14:64
    const {id}=await api('start',{n,m:n,workers:2})
    await wait(r=>r.tests>4096&&r.dense67&&r.total===total&&r.preview.length>0&&r.stats.pairTests>0&&r.stats.resumedStack>0)
    await api('pause',{id})
    const saved=await wait(r=>r.status==='paused')
    assert(saved.tree7&&saved.links71&&saved.treeProfile?.rowLinks&&saved.treeProfile?.columnLinks&&saved.stats.linkMatrices&&saved.denseKey&&saved.stats.pairTests>0)
    assert.equal(saved.total,total)
    const active=saved.tracks.filter(t=>t.tests)
    assert(active.length&&active.some(t=>t.section))
    assert(saved.fraction>0||Number.isFinite(saved.logFraction))
    assert(active.every(t=>t.fraction<1&&(!t.section||t.section.fraction>=0&&t.section.fraction<1)))
    await app.close()
    app=await create()
    const restored=await api()
    assert.deepEqual([restored.id,restored.status,restored.tests,restored.generated,restored.stats.pairTests],
                     [saved.id,'paused',saved.tests,saved.generated,saved.stats.pairTests])
    const positions=r=>r.tracks.map(t=>[t.fraction,t.logFraction,t.section])
    assert.deepEqual(positions(restored),positions(saved))
    await api('resume',{id,workers:1})
    const next=await wait(r=>r.tests>restored.tests&&r.stats.pairTests>restored.stats.pairTests)
    await api('pause',{id})
    await wait(r=>r.status==='paused')
    console.log({platform:process.platform,n,resumedStack:saved.stats.resumedStack,saved:saved.tests,resumed:next.tests,pairTests:saved.stats.pairTests})
  }finally{await app?.close()}
}
// Windows keeps the staged DLL locked until the process exits.
if(process.argv[2]==='--child'){
  test(process.argv[3]).catch(e=>{console.error(e);process.exitCode=1})
}else{
  const temp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-smoke7-'))
  try{
    require('node:child_process').execFileSync(process.execPath,[__filename,'--child',temp],
      {stdio:'inherit',windowsHide:true})
  }finally{
    assert.equal(path.dirname(fs.realpathSync(temp)),fs.realpathSync(os.tmpdir()))
    assert.match(path.basename(temp),/^kap-smoke7-[a-zA-Z0-9]+$/)
    fs.rmSync(temp,{recursive:true,force:true,maxRetries:5})
  }
}
