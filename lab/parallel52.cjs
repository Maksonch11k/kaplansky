'use strict'
// One worker per interval. Measure until the slowest ordinal stop,
// including the real shared proof store. No work stealing or live DB.
const assert=require('node:assert/strict')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createHash}=require('node:crypto')
const cases=require('./live52.json')
const resources=require('../resources.cjs')
async function measure(where,round){
  const root=path.resolve(where)
  const {Store,maxMemo}=require(path.join(root,'store.cjs'))
  const version=require(path.join(root,'package.json')).version
  const {n,m}=cases[0]
  for(let tries=0;resources.admit(cases.length)<cases.length;tries++){
    if(tries>=30)throw Error('Insufficient memory for simultaneous workers')
    await new Promise(resolve=>setTimeout(resolve,1000))
  }
  const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-bench52-'))
  const store=new Store(tmp)
  const r={id:'bench',n,m,tests:0,done:0,generated:0,total:null,open:0,status:'paused',tasks:[],reuse:{saved:0}}
  const pool=[]
  let hits=0,commits=0
  try{
    for(const {E,i,start,end} of cases){
      const workerData={role:'search',n,m,ms:240,maxMemo,origin:n+'\u00d7'+m,seed:store.seed}
      const worker=new Worker(path.join(root,'worker.cjs'),{workerData})
      const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
      pool.push({worker,offset:0,task:{index:Math.floor(i/100)-1,key:i%100,edges:E,cursor:mark(start),until:mark(end)}})
    }
    const send=async (w,tasks)=>{
      const delta=store.series.slice(w.offset)
      w.offset=store.series.length
      if(w.offset>maxMemo*2){
        const cut=w.offset-maxMemo
        store.series.splice(0,cut)
        for(const v of pool)v.offset=Math.max(0,v.offset-cut)
      }
      w.worker.postMessage({tasks,delta})
      return (await once(w.worker,'message'))[0].batch
    }
    await Promise.all(pool.map(w=>send(w,[])))
    const start=performance.now()
    const times=await Promise.all(pool.map(async w=>{
      do{
        if(resources.available()<640)throw Error('Memory pressure during benchmark')
        const [z]=await send(w,[w.task])
        assert(z.done===!z.cursor&&!z.open&&!z.candidates.length)
        assert(z.tests&&++commits<2000)
        w.task.cursor=z.cursor
        r.tests+=z.tests
        hits+=z.hits
        store.save(r,[],z.saved)
      }while(w.task.cursor)
      return Math.round(performance.now()-start)
    }))
    console.log(JSON.stringify({version,round,n,m,workers:pool.length,ms:performance.now()-start,nodes:r.tests,saved:r.reuse.saved,hits,commits,times}))
  }finally{
    await Promise.all(pool.map(w=>w.worker.terminate()))
    await store.close()
    for(const item of fs.readdirSync(tmp))fs.unlinkSync(path.join(tmp,item))
    fs.rmdirSync(tmp)
  }
}
async function main(){
  const roots=[process.env.KAP_51,path.join(__dirname,'..')].filter(Boolean)
  for(let i=0;i<Number(process.argv[2]||3);i++)
    for(const v of (i%2?roots.slice().reverse():roots))await measure(v,i)
}
main().catch(e=>{console.error(e);process.exitCode=1})
