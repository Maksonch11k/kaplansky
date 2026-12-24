'use strict'
// Time a real worker including proof exchange, cursor replays, IPC and
// SQLite commits on a temporary database. No access to any live run.
const assert=require('node:assert/strict')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createHash}=require('node:crypto')
const all=process.env.KAP_BENCH_RECENT==='1'?require('./recent54.json'):require('./live54.json')
async function measure(where,round,cases){
  const root=path.resolve(where)
  const {Store,maxMemo}=require(path.join(root,'store.cjs'))
  const version=require(path.join(root,'package.json')).version
  const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-bench54-'))
  const {n,m}=cases[0]
  const store=new Store(tmp)
  const w=new Worker(path.join(root,'worker.cjs'),{workerData:{role:'search',n,m,ms:240,maxMemo,origin:n+'\u00d7'+m,seed:store.seed}})
  let offset=0
  const r={id:'bench',n,m,tests:0,done:0,generated:0,total:null,open:0,status:'paused',tasks:[],reuse:{saved:0}}
  try{
    await once(w,'online')
    const send=async tasks=>{
      const delta=store.series.slice(offset)
      offset=store.series.length
      if(offset>maxMemo*2){store.series.splice(0,offset-maxMemo);offset=maxMemo}
      w.postMessage({tasks,delta})
      return (await once(w,'message'))[0].batch
    }
    await send([])
    for(const t of cases){
      const {E,i}=t
      const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
      let cursor=mark(t.start),until=mark(t.end),calls=0,hits=0,local=0
      const initial=r.tests,prev=r.reuse.saved
      const start=performance.now()
      do{
        const [z]=await send([{index:i-1,key:t.key,edges:E,cursor,until}])
        assert(z.done===!z.cursor&&!z.open&&!z.candidates.length)
        assert(z.tests&&++calls<250)
        cursor=z.cursor
        r.tests+=z.tests
        hits+=z.hits
        local+=z.stats.memoHits||0
        store.save(r,[],z.saved)
      }while(cursor)
      const ms=performance.now()-start
      console.log(JSON.stringify({version,round,n,m,i,key:t.key,calls,nodes:r.tests-initial,ms,hits,local,saved:r.reuse.saved-prev}))
    }
  }finally{
    await w.terminate()
    await store.close()
    for(const item of fs.readdirSync(tmp))fs.unlinkSync(path.join(tmp,item))
    fs.rmdirSync(tmp)
  }
}
async function main(){
  const roots=[process.argv[2],process.argv[3],path.join(__dirname,'..')]
  for(let i=0;i<Number(process.argv[4]||3);i++){
    for(let j=0;j<3;j++)await measure(roots[(i+j)%3],i,all)
  }
}
main().catch(e=>{console.error(e);process.exitCode=1})
