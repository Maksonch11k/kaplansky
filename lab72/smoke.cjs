'use strict'
// Test the default algorithm through the server and real workers. Every
// request goes to an ephemeral port with a new temporary database.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:sleep}=require('node:timers/promises')
const assert=require('node:assert/strict')
const {createApp}=require('../server.cjs')
async function test(){
  const folder=fs.mkdtempSync(path.join(os.tmpdir(),'kap-smoke72-'))
  const start=()=>createApp({port:0,folder,history:false,ms:60,minWorkers:0})
  let app,token
  async function api(op='state',body){
    const res=await fetch('http://127.0.0.1:'+app.port+'/api/'+op,body?{
      method:'POST',headers:{'content-type':'application/json','x-run-token':token},
      body:JSON.stringify(body)}:{})
    const data=await res.json()
    assert(res.ok,JSON.stringify(data).slice(0,200))
    if(op.startsWith('estimate?'))return data
    assert(!data.warning,data.warning)
    token=data.token
    return data.run
  }
  async function wait(id,ok){
    let r
    for(let i=0;i<350;i++){
      r=await api()
      assert.equal(r.id,id)
      assert.notEqual(r.status,'error',r.reason)
      if(ok(r))return r
      await sleep(50)
    }
    throw Error('Timed out '+JSON.stringify([r.n,r.m,r.status,r.reason,r.tests,r.stats.pairTests]))
  }
  async function pause(id){
    await api('pause',{id})
    return wait(id,r=>r.status==='paused')
  }
  try{
    app=await start()
    await api()
    for(const [n,m] of [[12,10],[3,40],[12,12],[1000,1000]]){
      const a=Math.min(n,m),b=Math.max(n,m)
      const est=await api('estimate?n='+n+'&m='+m)
      assert(est.frontier72&&est.lazy72)
      assert.equal(est.transposed,n>m)
      assert.equal(est.total,a-1-Math.ceil(a/(b-1)))
      const {id}=await api('start',{n,m,workers:1})
      await wait(id,r=>r.tests>=256&&r.stats.pairTests>0&&r.preview.length)
      const saved=await pause(id)
      assert(saved.frontier72&&saved.total===est.total&&saved.tracks.some(t=>t.tests>0))
      assert.equal(saved.transposed,n>m)
      await app.close()
      app=await start()
      const restored=await api()
      for(const field of ['id','status','tests','done','generated','fraction','stats'])
        assert.deepEqual(restored[field],saved[field],field)
      await api('resume',{id,workers:1})
      const moved=await wait(id,r=>r.tests>saved.tests&&r.stats.pairTests>saved.stats.pairTests)
      await pause(id)
      console.log(n+'x'+m,'restarted',saved.tests,'->',moved.tests,'checks,',est.total,'roots')
    }
  }finally{
    await app?.close()
    assert.equal(path.dirname(fs.realpathSync(folder)),fs.realpathSync(os.tmpdir()))
    assert.match(path.basename(folder),/^kap-smoke72-[a-zA-Z0-9]+$/)
    fs.rmSync(folder,{recursive:true,force:true,maxRetries:5})
  }
}
test().catch(e=>{console.error(e);process.exitCode=1})
