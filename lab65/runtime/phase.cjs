'use strict'
const {Worker}=require('node:worker_threads'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const {groups,cmp,mark,hash}=require('./suite.cjs')
const [copy,mode,folder,phase]=process.argv.slice(2)
assert(['vA','vB','project','joint','vA30','joint30'].includes(copy)&&['online','frozen','off'].includes(mode)&&/^trial-[a-zA-Z0-9]{6}$/.test(folder))
const root=path.join(__dirname,copy),base=path.join(__dirname,'tmp',folder)
const ms=Number(process.env.SLICE_MS||240),learn=mode!=='off',write=mode==='online'&&phase==='stream'
const guard=process.env.SUITE==="stars"&&process.env.ONE_PACKET==="1"
assert(['stream','replay'].includes(phase))
assert(Number.isSafeInteger(ms)&&ms>0&&ms<=60000)
assert(fs.lstatSync(base).isDirectory()&&fs.realpathSync(base)===base)
if(phase==='stream')assert.equal(fs.readdirSync(base).length,0)
const now=()=>performance.now(),cpu=()=>{const {user,system}=process.cpuUsage();return(user+system)/1000}
const log=x=>console.log(JSON.stringify({copy,mode,phase,folder,...x}))
const attach=process.env.PROFILE?require("./cost.cjs")(root):null
const {Store,version,maxMemo,maxRules}=require(root+'/store.cjs')
const store=new Store(base,undefined,{history:process.env.HISTORY!=="0"}),b=store.bank,seeds=new Set(store.series.slice(0,store.seed).map(x=>x[0]))
const profile=attach?.(b)
const opened=now(),used=[]
const note=path.join(base,'original.json')
const initialBank=phase==='stream'?b.db.prepare('select coalesce(max(id),0) as id from facts').get().id:JSON.parse(fs.readFileSync(note))
if(phase==='stream')fs.writeFileSync(note,JSON.stringify(initialBank))
const injected=phase==='stream'&&mode==='online'&&copy==='vB'?require('./hints.cjs')(root,store,process.env.EXPERIMENT):undefined
const bytes=()=>fs.readdirSync(base).reduce((s,k)=>s+fs.statSync(path.join(base,k)).size,0)
function listen(w){
 return new Promise((ok,no)=>{
 const fail=e=>{cleanup();no(e)},exit=c=>fail(Error('worker exited '+c)),msg=x=>{cleanup();ok(x)}
 const cleanup=()=>{w.off('error',fail);w.off('exit',exit);w.off('message',msg)}
 w.once('error',fail);w.once('exit',exit);w.once('message',msg)
 })
}
async function run({id,xs}){
 const start=now(),initial=cpu(),{n,m}=xs[0]
 store.compact()
 const watermark=b.db.prepare('select coalesce(max(id),0) as id from facts').get().id
 const knowledge=learn?b.share():undefined
 let offset=0,ruleOffset=0,serial=b.ram.serial,lessonId=knowledge?.lesson?.id
 const w=new Worker(path.join(__dirname,'probe.cjs'),{workerData:{root,role:'search',n,m,ms,origin:n+'×'+m,maxMemo,learning:learn,knowledge,seed:store.seed}})
 const ready=await listen(w);assert(ready.ready)
 assert.equal(ready.archive,learn?383271:0)
 const r={id:phase+'-'+id,version,n,m,tests:0,done:0,generated:0,total:null,open:0,status:'running',tasks:[],reuse:{saved:0}}
 const st={id,watermark,startup:now()-start,archive:ready.archive,dispatch:0,work:0,workCPU:0,save:0,packets:0,hits:0,saved:0,rules:0,lessons:knowledge?.lesson?.keys?.length||0,updates:0,trialHits:0,coldHits:0,earlyHits:0,subsetHits:0,rows:[]}
 const keys=new Map()
 let data
 st.commits=0
 function flush(){
  if(!data)return
  const t=now()
  if(write)store.save(r,[],data.saved,undefined,data.rules,[...data.usage.values()],[...data.pending])
  else store.save(r)
  data=null;st.save+=now()-t;st.commits++
 }
 for(const x of xs){
  let cursor=x.from||null,tests=0,calls=0
  const counters={byJoint:0,jointNodes:0,jointProbes:0,jointStopped:0}
  const t0=now()
  do{
   const t=now()
   const delta=learn?store.series.slice(offset):[],clauses=learn?store.ruleLog.slice(ruleOffset):[],blocks=learn?b.ram.delta(serial):undefined,lesson=learn?b.lesson(lessonId):undefined
   if(lesson){lessonId=lesson.id;st.updates++}
   serial=b.ram.serial;offset=store.series.length;ruleOffset=store.ruleLog.length
   const response=listen(w)
   w.postMessage({tasks:[{index:x.i,key:0,edges:x.E,cursor,until:x.until}],delta,clauses,blocks,lesson,reduce:false,splitSoon:false})
   const {batch,work,cpu,projections,mining}=await response
   if(copy.startsWith('joint')){
    assert.equal(mining?.mode,Number(process.env.KAP_MINING65||0))
    assert.equal(projections?.budget,0)
    st.mining=mining
   }
   if(copy==='project'){
    assert.equal(projections?.budget,process.env.KAP_PROJECT65==='1'?65536:Number(process.env.KAP_PROJECT65||0))
    st.projections=projections
   }
   st.dispatch+=now()-t;st.work+=work;st.workCPU+=cpu;st.packets++
   assert.equal(batch.length,1)
   const z=batch[0]
   assert.equal(z.index,x.i);assert.equal(z.key,0)
   assert(z.done===!z.cursor&&!z.open&&!z.samples?.length&&!z.candidates.length)
   if(z.stats.byJoint)assert(!cursor&&z.done&&z.maxFull===m&&!z.wide)
   for(const k of Object.keys(counters))counters[k]+=z.stats[k]||0
   assert(++calls<1000)
   if(z.cursor){mark(x,z.cursor);assert(cmp(cursor?.path||[],z.cursor.path)<0&&cmp(z.cursor.path,x.until?.path||[Infinity])<0)}
   cursor=z.cursor
   tests+=z.tests;r.tests+=z.tests
   st.hits+=z.hits;st.saved+=z.saved.length;st.rules+=z.rules.length
   for(const k of ['trialHits','coldHits','earlyHits','subsetHits'])st[k]+=z.stats[k]||0
   for(const [key,hits] of z.usage)keys.set(key,(keys.get(key)||0)+hits)
   data??={saved:[],rules:[],usage:new Map(),pending:new Set(),began:now(),slices:0}
   data.slices++
   data.saved.push(...z.saved);data.rules.push(...z.rules)
   for(const k of z.pending)data.pending.add(k)
   for(const row of z.usage){
    const prev=data.usage.get(row[0])
    if(!prev)data.usage.set(row[0],row)
    else {prev[1]+=row[1];prev[2]+=row[2]}
   }
   r.bench={i:x.i,cursor,until:x.until,done:z.done}
   if(guard&&cursor)(r.unfinished??=[]).push({i:x.i,j:x.j,cursor})
   if((z.done||guard)&&x===xs.at(-1))r.status='paused'
   if(r.status==='paused'||now()-data.began>=(ms>=160&&ms<=350?ms*.8:400)||data.slices>=512||data.saved.length+data.rules.length+data.usage.size>=4096||data.pending.size>=16384)flush()
   if(store.series.length>maxMemo*2){const k=store.series.length-maxMemo;store.series.splice(0,k);offset=Math.max(0,offset-k)}
   if(store.ruleLog.length>maxRules*2){const k=store.ruleLog.length-maxRules;store.ruleLog.splice(0,k);ruleOffset=Math.max(0,ruleOffset-k)}
  }while(cursor&&!guard)
  const record={done:!cursor,remaining:cursor||undefined,i:x.i,j:x.j,calls,...counters,from:x.from?.hash||null,until:x.until?.hash||null,tests,wall:now()-t0}
  st.rows.push(record)
  if(process.env.SUITE==='stars')process.stderr.write(JSON.stringify({id,...record})+'\n')
 }
 await w.terminate()
 used.push({id,watermark,keys})
 log({...st,unfinished:r.unfinished?.length||0,profile:profile?.(),reads:Number(Atomics.load(b.reads,0)),tests:r.tests,experience:r.experience,cpu:cpu()-initial,wall:now()-start,rss:process.memoryUsage.rss(),bytes:bytes()})
}
async function main(){
 const seq=groups
 for(const g of seq)await run(g)
 const checkpoint=store.load()
 for(const {id,xs} of seq){
  const r=checkpoint.get(phase+'-'+id)
  assert(r?.status==='paused'&&(r.bench.done||guard&&r.unfinished?.at(-1)?.i===r.bench.i)&&r.bench.i===xs.at(-1).i)
  assert.deepEqual(r.bench.until,xs.at(-1).until)
 }
 const t=now()
 await store.close()
 const elapsed=now()
 log({total:true,guard,closures:process.env.KAP_CLOSURES65,mining:process.env.KAP_MINING65,joint:process.env.KAP_JOINT,injected,initialBank,version,elapsed,cpu:cpu(),opened,close:elapsed-t,peakKiB:process.resourceUsage().maxRSS,ms,bytes:bytes(),suite:hash(JSON.stringify(seq))})
 const db=new (require('node:sqlite').DatabaseSync)(b.file,{readOnly:true})
 const q=db.prepare('select id,kind,origin from facts where key=?')
 for(const {id,watermark,keys} of used){
  const before={system:0,pair:0,priorKeys:0,archive:0,examples:[]}
  for(const [key,hits] of keys){
   const f=q.get(key)
   if(f?.origin==='v4'||f?.origin==='history'||f?.id<=initialBank){before.archive+=hits;continue}
   if(!f||f.id>watermark||seeds.has(key))continue
   before.priorKeys++;before[f.kind?'pair':'system']+=hits
   if(!f.kind&&before.examples.length<2)before.examples.push([f.id,f.origin,hash(key),hits])
  }
  log({id,before})
 }
 db.close()
}
main().catch(e=>{console.error(e);process.exit(1)})
