'use strict'
process.env.KAP_ENUMERATE='1' // exercise the real queue even for previously proved dimensions
const threads=require('node:worker_threads'),assert=require('node:assert/strict')
const os=require('node:os'),fs=require('node:fs'),path=require('node:path')
const now=()=>performance.now()
const cpu=()=>{const {user,system}=process.threadCpuUsage();return (user+system)/1000}
function sqlite(){
  const {StatementSync,DatabaseSync}=require('node:sqlite')
  const s={sql:0,calls:0,commit:0}
  for(const [type,methods] of [[DatabaseSync,['exec','prepare']],[StatementSync,['get','all','run']]]){
    for(const fn of methods){
      const f=type.prototype[fn]
      type.prototype[fn]=function(...args){
        const t=now()
        try{return f.apply(this,args)}
        finally{const ms=now()-t;s.calls++;s.sql+=ms;if(fn==='exec'&&args[0]==='COMMIT')s.commit+=ms}
      }
    }
  }
  return s
}
if(!threads.isMainThread){
  const {workerData,parentPort}=threads
  if(workerData.role!=='search')return
  const native=require(path.join(workerData.probeRoot,'native/kap.node'))
  const send=parentPort.postMessage.bind(parentPort),walk=native.walk
  const sql=sqlite(),timing=new Int32Array(4)
  let p
  parentPort.on('message',m=>{
    if(!m.tasks)return
    p={tid:threads.threadId,send:m.probeSend,begin:now(),cpu:cpu(),sql:sql.sql,slice:0,restore:0,setup:0,run:0,callback:0,walk:0,replays:0}
  })
  native.walk=function(...args){
    const t=now()
    const result=walk.call(this,...args,timing)
    if(p){
      p.walk+=now()-t
      p.slice++
      const resumed=args[0][5]!==0
      if(resumed)p.replays++
      p[resumed?'restore':'setup']+=(timing[0]-timing[2])/1000
      p.run+=(timing[1]-timing[3])/1000
      p.callback+=(timing[2]+timing[3])/1000
    }
    return result
  }
  parentPort.postMessage=msg=>{
    if(msg.batch){
      p.cpu=cpu()-p.cpu;p.sql=sql.sql-p.sql;p.end=now()
      msg.probe=p;p=null
    }
    return send(msg)
  }
  return
}
const [which='64',w='2',min='1',size='5x12',seconds='6',seed='0',cycles='1']=process.argv.slice(2)
const [n,m]=size.split('x').map(Number),workers=+w,minWorkers=+min
assert(['62','64','opt'].includes(which)&&workers+minWorkers<=3&&workers>=1&&minWorkers>=0)
const root=path.join(__dirname,'v'+which)
const get=f=>require(path.join(root,f))
threads.Worker=class extends threads.Worker{
  constructor(name,options){
    super(name,options?.workerData?.role==='search'?{...options,workerData:{...options.workerData,probeRoot:root},execArgv:['--require',__filename]}:options)
  }
  postMessage(data,...rest){
    if(data?.tasks)data.probeSend=now()
    return super.postMessage(data,...rest)
  }
}
const {Store}=get('store.cjs'),{Jobs}=get('jobs.cjs')
const version=get('package.json').version
assert.equal(get('engine/turbo.cjs').backend,'native')
const sql=sqlite()
const delay=require('node:timers/promises').setTimeout
const round=x=>Math.round(x*100)/100
const sum=(list,f)=>list.reduce((v,x)=>v+f(x),0)
const max=(list,f)=>list.reduce((v,x)=>Math.max(v,f(x)),0)
function measure(log,events){
  const begin=Math.min(...log.map(x=>x.begin)),end=max(log,x=>x.end)
  const pool=workers*(end-begin)
  const total={workers:0,incoming:0,dispatch:0,transit:0,boundary:0,waiting:0,saveWait:0,reduceWait:0,peakWait:0}
  const lanes=new Map()
  for(const packet of log){
    const q=lanes.get(packet.tid)||[]
    lanes.set(packet.tid,q)
    q.push(packet)
  }
  assert.equal(lanes.size,workers)
  for(const q of lanes.values()){
    const last=q.at(-1)
    total.boundary+=q[0].begin-begin+end-last.end
    for(let i=0;i<q.length;i++){
      const p=q[i]
      total.workers+=p.end-p.begin
      if(!i)continue
      const prev=q[i-1]
      assert(prev.end<=prev.recv&&prev.recv<=p.send&&p.send<=p.begin)
      total.incoming+=prev.recv-prev.end
      total.dispatch+=p.send-prev.recv
      total.transit+=p.begin-p.send
      const wait=p.begin-prev.end
      total.waiting+=wait
      total.peakWait=Math.max(total.peakWait,wait)
      for(const e of events)total[e.kind+'Wait']+=Math.max(0,Math.min(e.end,p.begin)-Math.max(e.begin,prev.end))
    }
  }
  assert(Math.abs(total.workers+total.waiting+total.boundary-pool)<1e-4)
  assert(Math.abs(total.waiting-total.incoming-total.dispatch-total.transit)<1e-4)
  for(const k of ['cpu','sql','walk','slice','restore','replays','setup','run','callback'])total[k]=sum(log,p=>p[k])
  assert(total.run>0&&total.walk>=total.run+total.restore+total.setup+total.callback-1)
  total.outsideWalk=total.workers-total.walk
  total.queuePeak=max(log,p=>p.pending)
  total.batchPeak=max(log,p=>p.conflicts)
  total.saturated=log.filter(p=>p.saturated).length
  total.rootPeak=max(log,p=>p.roots)
  return {pool,occupied:100*total.workers/pool,threadCPU:100*total.cpu/pool,nativePct:100*total.run/pool,...total}
}
async function phase(dir,pass,expected){
  const boot=now(),log=[],events=[]
  const store=new Store(dir,undefined,{history:process.env.HISTORY==='1'})
  const jobs=new Jobs(store,{minWorkers,ms:Number(process.env.PACKET||240),archive:process.env.HISTORY==='1'})
  try{
    if(!pass&&+seed){
      const b=store.bank
      const keys=require('node:zlib').gunzipSync(fs.readFileSync(path.join(__dirname,'wide.txt.gz'))).toString().trim().split('\n').slice(0,+seed)
      assert.equal(keys.length,+seed)
      b.db.exec('BEGIN IMMEDIATE')
      for(const key of keys)b.pendingCount+=b.enqueue.run(key,n+'×'+m).changes
      b.db.exec('COMMIT')
      assert.equal(b.pendingCount,+seed)
    }
    const startPending=store.bank.pendingCount
    const baseSQL={...sql}
    function watch(obj,fn,kind){
      const orig=obj[fn]
      obj[fn]=function(...args){
        const begin=now(),before=sql.sql
        try{return orig.apply(this,args)}
        finally{
          if(kind==='save'&&args[0]?.status==='running'&&args[0]?.tests>0)
            Atomics.wait(new Int32Array(new SharedArrayBuffer(4)),0,0,Math.max(0,160-(now()-begin)))
          events.push({kind,begin,end:now(),sql:sql.sql-before,lane:args[0]?.lane})
        }
      }
    }
    watch(store,'save','save');watch(jobs.reduction,'finish','reduce')
    const receive=jobs.receive.bind(jobs)
    const keys=new Set()
    jobs.receive=(w,msg)=>{
      const p=msg.probe
      p.recv=now();p.pending=store.bank.pendingCount;p.roots=jobs.active.r.tasks.length
      p.conflicts=sum(msg.batch,x=>x.pending?.length||0)
      p.saturated=msg.batch.some(x=>x.pending?.length>=4096)
      p.parts=msg.batch.map(x=>[x.index,x.key,x.tests,x.pending?.length||0])
      p.tests=sum(msg.batch,x=>x.tests)
      if(process.env.CAPTURE&&keys.size<50000)for(const item of msg.batch)for(const key of item.pending||[])keys.add(key)
      log.push(p)
      return receive(w,msg)
    }
    if(pass)assert.equal(jobs.runs.get(expected.id).tests,expected.tests)
    const begin=now(),mainCPU=cpu()
    const {id}=jobs.start({n,m,workers})
    if(pass)assert.equal(id,expected.id)
    let lag=0
    while(jobs.active&&now()-begin<+seconds*1000){
      const t=now()
      await delay(15)
      lag=Math.max(lag,now()-t-15)
    }
    const stop=now()
    if(jobs.active)jobs.command('pause',{id})
    while(jobs.active)await delay(15)
    const end=now(),{run,reduction}=jobs.state(id)
    assert.equal(run.status,'paused',run.reason)
    assert(!reduction.error,reduction.error)
    assert.equal(run.tests-(expected?.tests||0),sum(log,p=>p.tests))
    const afterCPU=cpu()
    const data={boot:begin-boot,wall:end-begin,timeToFirst:log[0].begin-begin,tail:end-stop,lag,
      mainCPU:afterCPU-mainCPU,mainSQL:sql.sql-baseSQL.sql,commitSQL:sql.commit-baseSQL.commit,
      sqlCalls:sql.calls-baseSQL.calls,startPending,endPending:reduction.pending,
      conflicts:sum(log,p=>p.conflicts),checks:sum(log,p=>p.tests),packets:log.length,
      ...measure(log,events)}
    for(const kind of ['save','reduce']){
      const subset=events.filter(e=>e.kind===kind)
      data[kind+'Calls']=subset.length
      data[kind]=sum(subset,e=>e.end-e.begin)
      data[kind+'Peak']=max(subset,e=>e.end-e.begin)
      data[kind+'SQL']=sum(subset,e=>e.sql)
    }
    if(process.env.CAPTURE)fs.writeFileSync('captured.txt.gz',require('node:zlib').gzipSync([...keys].join('\n')+'\n'),{flag:'wx'})
    if(process.env.LOG)fs.writeFileSync(process.env.LOG+'.'+pass+'.json',JSON.stringify({log,events,begin,stop,end}))
    console.log(JSON.stringify({version,which,size,w:workers,min:minWorkers,pass,history:process.env.HISTORY==='1',packetMs:Number(process.env.PACKET||240),seconds:+seconds,...Object.fromEntries(Object.entries(data).map(([k,v])=>[k,round(v)]))}))
    return {id,tests:run.tests}
  }finally{await jobs.close()}
}
async function main(){
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap-bench64-'))
  let expected
  try{for(let pass=0;pass<+cycles;pass++)expected=await phase(dir,pass,expected)}
  finally{fs.rmSync(dir,{recursive:true,force:true})}
}
main().catch(e=>{console.error(e);process.exitCode=1})
