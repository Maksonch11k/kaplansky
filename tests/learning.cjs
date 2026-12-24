'use strict'
const {native}=require('../engine/backend.cjs')
const {slice}=require('../engine/turbo.cjs')
const {Store,maxMemo,verifiedRule}=require('../store.cjs')
const assert=require('node:assert/strict')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createHash}=require('node:crypto')
const sha=s=>createHash('sha256').update(s).digest('hex')
const task=require('../lab/live55.json')[7]
const {n,m,E}=task
const mark=path=>({v:4,path,hash:sha(JSON.stringify(['turbo4',n,m,E,true,path]))})
const begin=mark(task.start),until=mark(task.end)
const run={id:'test',n,m,tests:0,done:0,generated:0,total:null,open:0,status:'paused',tasks:[],reuse:{saved:0}}

async function replay(store,clauses){
  const w=new Worker(path.join(__dirname,'..','worker.cjs'),{workerData:{n,m,ms:30000,origin:n+'x'+m,maxMemo}})
  let cursor=begin,nodes=0,learned=0,hits=0
  try{
    await once(w,'online')
    do{
      const answer=once(w,'message')
      w.postMessage({tasks:[{index:task.i-1,key:0,edges:E,cursor,until}],delta:[],clauses})
      clauses=[]
      const [{batch:[z]}]=await answer
      assert.equal(z.done,!z.cursor)
      assert(!z.open&&!z.candidates.length&&z.tests>0)
      hits+=z.stats.byRule||0
      learned+=z.stats.learnedRules||0
      nodes+=z.tests
      store.save(run,[],[],undefined,z.rules)
      cursor=z.cursor
    }while(cursor)
    return {hits,learned,nodes}
  }finally{await w.terminate()}
}
async function main(){
  if(!native?.rule){assert.notEqual(process.env.KAP_REQUIRE_NATIVE,'1');return}
  const valid=[0,0,1,0,1,0,1,1,0],only3=[3,0,1,0,1,0,1,1,2],wrong=[0,...only3.slice(1)]
  assert(verifiedRule(valid)&&verifiedRule(only3))
  for(const a of [wrong,[4,...only3.slice(1)],[0,...valid.slice(1,5),...valid.slice(1,5)],[-1,...valid.slice(1)],null,[],[0.1,...valid.slice(1)]])assert(!verifiedRule(a))
  const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-learning56-'))
  let store
  try{
    store=new Store(tmp)
    const key='[2,[[1]]]',origin='test'
    const entry=reason=>({key,reason,origin,digest:sha(JSON.stringify([key,reason,origin]))})
    const reason=require('../engine/index.cjs').solveRelations(2,[[1]])
    assert(['failed','solvable'].includes(reason))
    assert.equal(store.restoreMemo([entry('unknown'),entry(reason==='failed'?'solvable':'failed'),
                                   {...entry(reason),digest:'wrong'}]),0)
    const good=store.restoreMemo([entry(reason),entry(reason)])
    assert.equal(good,1)
    const cold=await replay(store,[])
    assert(cold.learned>0&&store.rules.size>0)
    const saved=Array.from(store.rules.values())
    const falseKey=JSON.stringify(wrong)
    const sign=require('../transfer/verify.cjs').digest
    store.bank.insert.run(falseKey,1,'pair','test',sign(falseKey,'pair','test'),0,0,1,null,null)
    store.bank.insert.run(JSON.stringify(only3),1,'pair','test','bad digest',0,3,1,null,null)
    await store.close()
    store=new Store(tmp)
    assert.deepEqual(store.memo.get(key),[key,reason,origin])
    assert.deepEqual(store.ruleLog,saved)
    const warm=await replay(store,store.ruleLog)
    assert(warm.hits>cold.hits)
    native.reset()
    const base=slice(n,m,E,begin,65536,{until,learning:false,local:true})
    assert(base.done&&!base.open&&base.tests>0)
    if(process.env.KAP_DISABLE_ARCHIVE!=='1')assert.equal(require('../transfer/archive.cjs').attach(native),383271)
    for(const a of saved)assert.equal(native.rule(Int32Array.from(a),1),1)
    let cursor=begin,parts=0
    do{
      assert.equal(slice(n,m,E,cursor,1,{until:cursor,local:true}).tests,0)
      const z=slice(n,m,E,cursor,37,{until,local:true})
      assert(!z.open&&z.tests>0&&++parts<1000)
      cursor=z.cursor
    }while(cursor)
    console.log('Reproved after restart, cold / warm',cold,warm,'baseline',base.tests,'slices',parts)
  }finally{
    if(store)await store.close()
    for(const item of fs.readdirSync(tmp))fs.unlinkSync(path.join(tmp,item))
    fs.rmdirSync(tmp)
  }
}
main().catch(e=>{console.error(e);process.exitCode=1})
