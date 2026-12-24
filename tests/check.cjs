'use strict'
// Exercise real HTTP dispatch and native workers even on tiny instances.
process.env.KAP_ENUMERATE='1'
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:delay}=require('node:timers/promises')
const engine=require('../engine/turbo.cjs')
const {createApp}=require('../server.cjs')
function kernel(){
  assert.equal(engine.backend,'native')
  for(const [n,m,total] of [[3,20,4],[4,15,28],[5,12,213],[6,10,2076],[7,10,21486],[8,10,253123]]){
    assert.equal(+engine.inventory(n,m).chosen,total)
  }
  for(const [n,m,num] of [[3,10,666],[4,6,634],[4,7,4371]]){
    let visits=0
    engine.generate(n,m,E=>{
      const ref=engine.slice(n,m,E,null,100000,{js:true})
      assert(ref.done&&!ref.open)
      const first=engine.slice(n,m,E,null,9,{parallel:true,aliases:false})
      let sum=first.tests
      if(first.cursor){
        assert.throws(()=>engine.slice(n,m,E,{...first.cursor,hash:'invalid'},1))
        const stops=[first.cursor,...first.cuts.map(z=>z.cursor)]
        for(let i=0;i<stops.length;i++){
          const r=engine.slice(n,m,E,stops[i],100000,{until:stops[i+1],aliases:false})
          assert(r.done&&!r.open)
          sum+=r.tests
        }
      }
      assert.equal(first.open,0)
      assert.equal(sum,ref.tests)
      visits+=sum
    })
    assert.equal(visits,num)
    console.log(n+'x'+m,visits,'native / JS / partitions OK')
  }
}
async function http(){
  const folder=fs.mkdtempSync(path.join(os.tmpdir(),'kap-turbo-check-'))
  let app
  try{
    app=await createApp({port:0,folder,ms:15})
    const url='http://127.0.0.1:'+app.port+'/api/'
    const state=async()=>await (await fetch(url+'state')).json()
    const {token,limits}=await state()
    const start=await fetch(url+'start',{method:'POST',headers:{'content-type':'application/json','x-run-token':token},body:JSON.stringify({n:4,m:6,workers:Math.min(2,limits.maxWorkers)})})
    assert.equal(start.status,200)
    const stop=Date.now()+60000
    while(Date.now()<stop){
      const s=await state()
      if(s.run?.status==='error')throw Error(s.run.reason)
      if(!s.activeId){
        assert.equal(s.run.status,'excluded')
        assert.equal(s.run.total,28)
        assert.equal(s.run.open,0)
        console.log('HTTP / workers / SQLite OK',s.run.tests)
        return
      }
      await delay(50)
    }
    throw Error('HTTP timeout')
  }finally{
    if(app)await app.close()
    fs.rmSync(folder,{recursive:true,force:true})
  }
}
kernel()
http().catch(e=>{console.error(e);process.exitCode=1})
