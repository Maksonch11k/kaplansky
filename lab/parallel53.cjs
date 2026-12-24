'use strict'
// Split fixed intervals over a small pool. Time to the last stop,
// including the real shared proof store. No work stealing or live DB.
const assert=require('node:assert/strict')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createHash}=require('node:crypto')
const all=require('./live53.json')
const threads=Number(process.argv[4]||2)
assert(Number.isInteger(threads)&&threads>0&&threads<=8)
const resources=require('../resources.cjs')
async function measure(where,round,cases){
  const root=path.resolve(where)
  const {Store,maxMemo}=require(path.join(root,'store.cjs'))
  const version=require(path.join(root,'package.json')).version
  const {n,m}=cases[0]
  for(let tries=0;resources.admit(threads)<threads;tries++){
    if(tries>=30)throw Error('Insufficient memory for simultaneous workers')
    await new Promise(resolve=>setTimeout(resolve,1000))
  }
  const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-bench53-'))
  const store=new Store(tmp)
  const r={id:'bench',n,m,tests:0,done:0,generated:0,total:null,open:0,status:'paused',tasks:[],reuse:{saved:0}}
  const pool=[]
  let hits=0,commits=0
  try{
    for(let i=0;i<threads;i++){
      const workerData={role:'search',n,m,ms:240,maxMemo,origin:n+'\u00d7'+m,seed:store.seed}
      const worker=new Worker(path.join(root,'worker.cjs'),{workerData})
      const queue=cases.filter((t,j)=>j%threads===i).map(t=>{
        const {E,i,key,start,end}=t
        const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
        return {index:i-1,key,edges:E,cursor:mark(start),until:mark(end)}
      })
      pool.push({worker,offset:0,queue})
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
      for(const task of w.queue)do{
        if(resources.available()<640)throw Error('Memory pressure during benchmark')
        const [z]=await send(w,[task])
        assert(z.done===!z.cursor&&!z.open&&!z.candidates.length)
        assert(z.tests&&++commits<2000)
        task.cursor=z.cursor
        r.tests+=z.tests
        hits+=z.hits
        store.save(r,[],z.saved)
      }while(task.cursor)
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
  const roots=[process.argv[2],path.join(__dirname,'..')].filter(Boolean)
  for(let i=0;i<Number(process.argv[3]||3);i++)
    for(const n of [3,5])for(const v of (i%2?roots.slice().reverse():roots))await measure(v,i,all.filter(t=>t.n===n))
}
main().catch(e=>{console.error(e);process.exitCode=1})
