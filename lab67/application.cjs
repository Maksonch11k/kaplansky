'use strict'
// This laboratory exercises the pre-7.1 traversal explicitly.
process.env.KAP_TREE7='0'
// A local, isolated server. An optional standalone 6.7.0 snapshot is
// consumed via a copy only, never by opening its live database for updates.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:sleep}=require('node:timers/promises')
const assert=require('node:assert/strict')
const {createApp}=require('../server.cjs')
const {Store,version}=require('../store.cjs')
const {DatabaseSync,backup}=require('node:sqlite')
const {verify,rule}=require('../transfer/verify.cjs')
async function test(folder,previous,knowledge){
  if(knowledge){
    const src=new DatabaseSync(knowledge,{readOnly:true})
    try{await backup(src,path.join(folder,'knowledge.sqlite'))}finally{src.close()}
  }
  let start=0,id,baseline=0,app,token
  if(previous){
    fs.copyFileSync(previous,path.join(folder,'runs.sqlite'),fs.constants.COPYFILE_EXCL)
    const s=new Store(folder)
    try{
      const r=[...s.load().values()].find(x=>x.dense67&&x.status==='running')
      assert(r&&r.version===version)
      start=r.tests;id=r.id
      r.status='paused';s.save(r)
    }finally{await s.close()}
  }
  async function api(op='state',body){
    const res=await fetch('http://127.0.0.1:'+app.port+'/api/'+op,body?{
      method:'POST',headers:{'content-type':'application/json','x-run-token':token},
      body:JSON.stringify(body)}:{})
    const data=await res.json()
    assert(res.ok,JSON.stringify(data).slice(0,200))
    assert(data.denseLearning)
    assert(!data.reduction.error,data.reduction.error)
    token=data.token
    if(data.run)assert(!['error','incompatible'].includes(data.run.status),data.run.reason)
    return data
  }
  function report({run:r,knowledge:k,reduction:m}){
    return {platform:process.platform,start,tests:r.tests,systems:k.systems,pairs:k.pairs,
      general:k.general,uses:k.uses,across:k.across,queue:m.pending,minimized:m.discovered,
      inline:r.stats.learnedRules,submitted:r.stats.denseQueued,long:r.stats.denseLong,
      applied:r.stats.byRule,lessons:r.stats.denseLessons,db:r.stats.denseSystems}
  }
  async function until(fn){
    let x
    for(let i=0;i<320;i++){
      x=await api()
      if(fn(x))return x
      await sleep(100)
    }
    throw Error('Timed out '+JSON.stringify(report(x)))
  }
  const create=(minWorkers)=>createApp({port:0,folder,minWorkers,history:false,ms:96})
  try{
    app=await create(1)
    const before=await api()
    baseline=before.knowledge.pairs
    if(knowledge)console.log('Before:',{pairs:baseline,systems:before.knowledge.systems,uses:before.knowledge.uses})
    if(previous)await api('resume',{id,workers:2})
    else id=(await api('start',{n:10,m:10,workers:2})).run.id
    await until(x=>x.run.tests>start+8192&&x.run.stats.denseQueued>0&&
      x.knowledge.pairs>baseline&&x.knowledge.uses>before.knowledge.uses&&x.run.stats.byRule>0)
    await api('pause',{id})
    const saved=await until(x=>x.run.status==='paused'&&x.reduction.pending===0)
    const a=report(saved)
    console.log(JSON.stringify(a))
    assert(a.pairs>baseline&&a.submitted>0&&a.minimized>0)
    assert.equal(a.inline,before.run?.stats?.learnedRules||0)
    await app.close()
    app=await create(0)
    const back=await api()
    assert.equal(back.run.tests,saved.run.tests)
    assert.equal(back.knowledge.pairs,saved.knowledge.pairs)
    assert.equal(back.run.status,'paused')
    await api('resume',{id,workers:1})
    await until(x=>x.run.tests>saved.run.tests+8192&&x.run.stats.learnedRules>0&&
      x.knowledge.uses>saved.knowledge.uses&&x.run.stats.byRule>saved.run.stats.byRule)
    await api('pause',{id})
    const resumed=await until(x=>x.run.status==='paused')
    console.log(JSON.stringify(report(resumed)))
    let pairs=0,systems=0
    const bank=app.store.bank
    for(const fact of bank.db.prepare("SELECT key,kind,reason,origin,digest FROM facts WHERE origin='10×10'").iterate()){
      if(fact.kind){assert(rule(JSON.parse(fact.key)));pairs++}
      else{assert(verify(fact.key,fact.reason,fact.origin,fact.digest));systems++}
    }
    assert(pairs>0)
    console.log('Verified independently:',{pairs,systems})
  }finally{await app?.close()}
}
const folder=fs.mkdtempSync(path.join(os.tmpdir(),'kap-learning67-'))
test(folder,process.argv[2],process.argv[3]).catch(e=>{console.error(e);process.exitCode=1}).finally(()=>{
  assert.equal(path.dirname(fs.realpathSync(folder)),fs.realpathSync(os.tmpdir()))
  assert.match(path.basename(folder),/^kap-learning67-[a-zA-Z0-9]+$/)
  fs.rmSync(folder,{recursive:true,force:true,maxRetries:5})
})
