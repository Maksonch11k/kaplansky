'use strict'
// Time a real worker including proof exchange, cursor replays, IPC and
// SQLite commits on a temporary database. No access to any live run.
const assert=require('node:assert/strict')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createHash}=require('node:crypto')
const suites=[require('./live55.json'),require('./live52.json')]
async function measure(where,round,cases){
  const root=path.resolve(where)
  const {Store,maxMemo}=require(path.join(root,'store.cjs'))
  const version=require(path.join(root,'package.json')).version
  const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-bench56-'))
  const {n,m}=cases[0]
  const store=new Store(tmp)
  const w=new Worker(path.join(root,'worker.cjs'),{workerData:{role:'search',n,m,ms:240,maxMemo,origin:n+'\u00d7'+m,seed:store.seed}})
  let offset=0,ruleOffset=0
  const r={id:'bench',n,m,tests:0,done:0,generated:0,total:null,open:0,status:'paused',tasks:[],reuse:{saved:0}}
  try{
    await once(w,'online')
    const send=async tasks=>{
      const delta=store.series.slice(offset)
      offset=store.series.length
      if(offset>maxMemo*2){store.series.splice(0,offset-maxMemo);offset=maxMemo}
      const clauses=store.ruleLog?.slice(ruleOffset)||[]
      ruleOffset=store.ruleLog?.length||0
      w.postMessage({tasks,delta,clauses})
      return (await once(w,'message'))[0].batch
    }
    await send([])
    for(const t of cases){
      const {E,i}=t
      const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
      let cursor=mark(t.start),until=mark(t.end),calls=0,hits=0,local=0,learned=0,matched=0,archived=0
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
        learned+=z.rules?.length||0
        matched+=z.stats.byRule||0
        archived+=z.stats.ruleArchive||0
        store.save(r,[],z.saved,undefined,z.rules)
      }while(cursor)
      const ms=performance.now()-start
      console.log(JSON.stringify({version,round,n,m,i,key:t.key,calls,nodes:r.tests-initial,ms,hits,local,matched,learned,archived,saved:r.reuse.saved-prev}))
    }
  }finally{
    await w.terminate()
    await store.close()
    for(const item of fs.readdirSync(tmp))fs.unlinkSync(path.join(tmp,item))
    fs.rmdirSync(tmp)
  }
}
async function main(){
  const roots=[process.argv[2],path.join(__dirname,'..')]
  for(let i=0;i<Number(process.argv[3]||3);i++){
    for(const all of suites)for(let j=0;j<2;j++)await measure(roots[(i+j)%2],i,all)
  }
}
main().catch(e=>{console.error(e);process.exitCode=1})
