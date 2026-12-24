'use strict'
process.env.KAP_ENUMERATE='1' // exercise the real queue even for previously proved dimensions
// node lab/runtime63.cjs [n m workers minimizers seconds [module-directory]]
// Read only the chosen executable sources. Never open an existing state.
const os=require('node:os'),fs=require('node:fs'),path=require('node:path')
const {setTimeout:delay}=require('node:timers/promises')
const base=path.resolve(process.argv[7]||path.join(__dirname,'..'))
// Instrument *both* releases identically, without modifying their code.
// Timestamps are taken in the search thread, even if the coordinator is
// blocked in SQLite. Packet time includes setup and local cache refresh.
const threads=require('node:worker_threads')
if(!threads.isMainThread){
  const {parentPort,workerData}=threads
  if(workerData.role==='search'){
    const send=parentPort.postMessage.bind(parentPort)
    let begin
    parentPort.on('message',m=>{if(m.tasks)begin=performance.now()})
    parentPort.postMessage=msg=>{
      if(msg.batch)msg.timing={begin,end:performance.now()}
      return send(msg)
    }
  }
  return
}
threads.Worker=class extends threads.Worker{
  constructor(name,options){
    super(name,options?.workerData?.role==='search'?{...options,execArgv:['--require',__filename]}:options)
  }
}
const {Jobs}=require(path.join(base,'jobs.cjs'))
const {Store}=require(path.join(base,'store.cjs'))
const {backend}=require(path.join(base,'engine/turbo.cjs'))
async function main(){
  const [n=5,m=12,workers=3,minWorkers=0,seconds=6]=process.argv.slice(2,7).map(Number)
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap-bench63-'))
  let jobs,store
  try{
    const history=process.env.KAP_BENCH_HISTORY==='1'
    const boot=performance.now()
    store=new Store(dir,undefined,{history})
    const bootMs=Math.round(performance.now()-boot)
    let creditMs=0,creditRows=0,offers=0
    const credit=store.bank.credit.get.bind(store.bank.credit)
    store.bank.credit.get=(...args)=>{
      const t=performance.now()
      const row=credit(...args)
      creditMs+=performance.now()-t
      ++creditRows
      return row
    }
    jobs=new Jobs(store,{minWorkers,archive:history})
    let commits=0,writeMs=0,packets=0,conflicts=0,dispatchMs=0,nextMs=0,underMs=0
    let maxSave=0,maxReduce=0,maxLag=0,reducedMs=0,waves=0
    const reducer=jobs.reduction,finish=reducer.finish.bind(reducer)
    reducer.finish=(...args)=>{
      const start=performance.now()
      finish(...args)
      const ms=performance.now()-start
      maxReduce=Math.max(ms,maxReduce)
      reducedMs+=ms;waves++
    }
    const windows=new Map()
    const save=store.save.bind(store),receive=jobs.receive.bind(jobs)
    store.save=(...args)=>{
      const start=performance.now()
      save(...args)
      const ms=performance.now()-start
      maxSave=Math.max(ms,maxSave)
      writeMs+=ms
      ++commits
    }
    jobs.receive=(w,msg)=>{
      ++packets
      const {begin,end}=msg.timing
      let q=windows.get(w)
      if(!q)windows.set(w,q={first:begin,last:begin,work:0})
      q.last=end;q.work+=end-begin
      for(const row of msg.batch){
        conflicts+=row.pending?.length||0
        offers+=row.usage?.length||0
      }
      const start=performance.now()
      const port=w.worker,send=port.postMessage
      port.postMessage=function(data){
        if(data.tasks)dispatchMs+=performance.now()-start
        return send.call(this,data)
      }
      receive(w,msg)
      port.postMessage=send
    }
    const start=performance.now()
    const {id}=jobs.start({n,m,workers})
    nextMs=performance.now()
    while(jobs.active && performance.now()-start<seconds*1000){
      const busy=jobs.active.pool.filter(w=>w.task!==null).length
      const now=performance.now()
      maxLag=Math.max(maxLag,now-nextMs-15)
      if(packets)underMs+=(now-nextMs)*(workers-busy)/workers
      nextMs=now
      await delay(15)
    }
    if(jobs.active)jobs.command('pause',{id})
    while(jobs.active)await delay(15)
    const elapsed=performance.now()-start
    const {run,reduction}=jobs.state(id)
    if(run.status==='error')throw Error(run.reason)
    if(reduction.error)throw Error(reduction.error)
    const round=Math.round
    const q=[...windows.values()]
    const span=q.reduce((n,x)=>n+x.last-x.first,0)
    const work=q.reduce((n,x)=>n+x.work,0)
    const full=q.length?(Math.max(...q.map(x=>x.last))-Math.min(...q.map(x=>x.first)))*workers:0
    console.log(JSON.stringify({base,backend,n,m,workers,minWorkers,status:run.status,
      elapsedMs:round(elapsed),tests:run.tests,testsPerSecond:round(run.tests*1000/elapsed),
      open:run.open,betweenMs:round(span-work),workerMs:round(work),poolMs:round(full),
      occupiedPct:full?round(work/full*1000)/10:null,
      history,bootMs,offers,creditRows,creditMs:round(creditMs),
      wal:store.wal?.info(),roots:run.done,packets,commits,writeMs:round(writeMs),dispatchMs:round(dispatchMs),
      maxLag:round(maxLag),maxSave:round(maxSave),waves,reducedMs:round(reducedMs),maxReduce:round(maxReduce),
      underMs:round(underMs),conflicts,pending:reduction.pending,incoming:reduction.incoming,
      walBytes:fs.readdirSync(dir).filter(x=>x.endsWith('-wal')).reduce((n,x)=>n+fs.statSync(path.join(dir,x)).size,0)}))
  }finally{
    if(jobs)await jobs.close()
    else if(store)await store.close()
    fs.rmSync(dir,{recursive:true,force:true})
  }
}
main().catch(e=>{console.error(e);process.exitCode=1})
