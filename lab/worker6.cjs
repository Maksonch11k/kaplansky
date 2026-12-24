'use strict'
// Time a real worker including proof exchange, cursor replays, IPC and
// SQLite commits on a temporary database. No access to any live run.
const assert=require('node:assert/strict')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {createHash}=require('node:crypto')
const suites=[...(process.argv.includes('--live63')?[require('./live63.json'),require('./hold63.json')]:[]),require('./live55.json'),require('./live52.json')]
async function measure(where,round,cases,work){
  const root=path.resolve(where)
  const {Store,maxMemo}=require(path.join(root,'store.cjs'))
  const version=require(path.join(root,'package.json')).version
  const tmp=work
  const {n,m}=cases[0]
  const store=new Store(tmp,null,{history:true})
  const w=new Worker(path.join(root,'worker.cjs'),{workerData:{role:'search',n,m,knowledge:store.bank?.share(),ms:240,maxMemo,origin:n+'\u00d7'+m,seed:store.seed}})
  let offset=0,ruleOffset=0,pages=store.bank?.ram.serial??store.bank?.ram.blocks.length??0
  const r={id:'bench',n,m,tests:0,done:0,generated:0,total:null,open:0,status:'paused',tasks:[],reuse:{saved:0}}
  try{
    await once(w,'online')
    const send=async tasks=>{
      const delta=store.series.slice(offset)
      offset=store.series.length
      if(offset>maxMemo*2){store.series.splice(0,offset-maxMemo);offset=maxMemo}
      const clauses=store.ruleLog?.slice(ruleOffset)||[]
      ruleOffset=store.ruleLog?.length||0
      const ram=store.bank?.ram
      const blocks=ram?.delta?ram.delta(pages):ram?.blocks.slice(pages)
      pages=ram?.serial??ram?.blocks.length??0
      w.postMessage({tasks,delta,clauses,blocks})
      return (await once(w,'message'))[0].batch
    }
    await send([])
    for(const t of cases){
      const {E,i}=t
      const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
      let cursor=t.from||mark(t.start),until=t.until||(t.end?mark(t.end):null),calls=0,hits=0,local=0,learned=0,matched=0,archived=0,early=0,cold=0,subsets=0,trialHits=0,sampled=0,writes=0
      const initial=r.tests,prev=r.reuse.saved
      const start=performance.now()
      do{
        const [z]=await send([{index:t.from?i:i-1,key:t.key,edges:E,cursor,until}])
        assert(z.done===!z.cursor&&!z.open&&!z.candidates.length)
        assert(z.tests&&++calls<250)
        cursor=z.cursor
        r.tests+=z.tests
        hits+=z.hits
        local+=z.stats.memoHits||0
        learned+=z.rules?.length||0
        matched+=z.stats.byRule||0
        archived+=z.stats.ruleArchive||0
        trialHits+=z.stats.trialHits||0;sampled+=z.stats.sampled||0
        early+=z.stats.earlyHits||0;cold+=z.stats.coldHits||0;subsets+=z.stats.subsetHits||0
        const tick=performance.now()
        store.save(r,[],z.saved,undefined,z.rules,z.usage)
        writes+=performance.now()-tick
      }while(cursor)
      const ms=performance.now()-start
      console.log(JSON.stringify({version,round,n,m,i,source:t.from?(cases===suites[0]?"live63":"hold63"):n===5?"live55":"live52",key:t.key,calls,nodes:r.tests-initial,ms,hits,local,matched,learned,archived,early,cold,subsets,trialHits,sampled,writes,bank:r.experience,saved:r.reuse.saved-prev}))
    }
  }finally{
    await w.terminate()
    await store.close()

  }
}
async function main(){
  const roots=[process.argv[2],path.join(__dirname,'..')]
  const dirs=roots.map(()=>fs.mkdtempSync(path.join(os.tmpdir(),'kap-bench6-')))
  try{
    for(let i=0;i<Number(process.argv[3]||2);i++){
      for(const all of suites)for(let j=0;j<2;j++){
        const k=(i+j)%2
        await measure(roots[k],i,all,dirs[k])
      }
    }
  }finally{
    for(const dir of dirs){
      for(const item of fs.readdirSync(dir))fs.unlinkSync(path.join(dir,item))
      fs.rmdirSync(dir)
    }
  }
}
main().catch(e=>{console.error(e);process.exitCode=1})
