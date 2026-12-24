'use strict'
process.env.KAP_DISABLE_ARCHIVE='1'
const {parentPort,workerData}=require('node:worker_threads')
if(parentPort){
 if(workerData.role==='search'){
   let begin;parentPort.on('message',()=>{begin=performance.now()})
   const send=parentPort.postMessage.bind(parentPort)
   parentPort.postMessage=msg=>send({...msg,begin,end:performance.now()})
 }
}else{
const fs=require('node:fs'),path=require('node:path'),os=require('node:os'),assert=require('node:assert/strict')
const variant='fastplan',workers=Number(process.argv[2]||1),pause=Number(process.argv[3]||0)
const {Jobs}=require(path.resolve('jobs.cjs')),{Store}=require(path.resolve('store.cjs'))
const start=2562,N=Number(process.argv[4]||7291),n=10,m=10
const now=()=>performance.now()
const folder=fs.mkdtempSync(path.join(os.tmpdir(),'burst64-'))
let launched=0,ready=0,loaded=0,packets=0,busy=0,first=Infinity,last=0,wait=0,match=0,save=0,commits=0,planner=0,serial=0,alg=0
let t0=now(),seen=new Set(),began=0
class Test extends Jobs{
 launch(data,reply){
   let prev=0
   const plan=data.role==='plan'
   if(!plan)launched++
   const w=super.launch(data,x=>{
     if(plan){
       if(!ready&&x.list)ready=now()-t0;planner++
       if('ordered' in x)x.total=N
     }else{
       packets++
       assert(Number.isFinite(x.begin))
       first=Math.min(first,x.begin);last=Math.max(last,x.end)
       if(prev)wait+=x.begin-prev
       prev=x.end;busy+=x.end-x.begin
       serial+=now()-x.end
     }
     const t=now();reply(x);alg+=now()-t
     const r=this.active?.r
     if(pause&&r&&r.done>=pause&&r.status==='running'&&!began){began=r.done;this.command('pause',{id:r.id})}
   })
   if(plan){
    const send=w.postMessage.bind(w)
    w.postMessage=x=>send(x.count?{...x,first:x.first+start,count:Math.min(x.count,N-x.first)}:x)
   }
   return w
 }
 apply(job,msg){
   assert(!seen.has(msg.index)&&msg.index>=0&&msg.index<N)
   assert(msg.done&&msg.tests===1&&!msg.open)
   seen.add(msg.index)
   return super.apply(job,msg)
 }
}
class Timed extends Store{
 matchRoot(...x){const t=now();const z=super.matchRoot(...x);match+=now()-t;return z}
 save(...x){const t=now();const z=super.save(...x);save+=now()-t;commits++;return z}
}
async function run(){
 let id,jobs
 try{
 for(let i=0;i<=(pause?1:0);i++){
   jobs=new Test(new Timed(folder),{archive:false})
   if(!loaded)loaded=now()-t0;const h=jobs.start({n,m,workers})
   id??=h.id;assert.equal(id,h.id)
   while(jobs.active&&now()-t0<20000)await new Promise(r=>setTimeout(r,3))
   const r=jobs.runs.get(id)
   assert.equal(r.workers,workers)
   assert.equal(r.done,seen.size);assert.equal(r.tests,r.done)
   assert.equal(r.status,pause&&!i?'paused':'excluded',r.reason)
   await jobs.close()
 }
 const wall=now()-t0
 jobs=new Test(new Timed(folder),{archive:false})
 const r=jobs.runs.get(id)
 if(N===7291){assert.equal(r.stats.byStart,6990);assert.equal(r.stats.collision,301)}
 if(N===512){assert.equal(r.stats.byStart,N);assert.equal(launched,0);assert.equal(packets,0)}
 assert.equal(r.status,'excluded')
 assert.equal(r.done,N);assert.equal(r.generated,N);assert.equal(r.total,N);assert.equal(r.open,0);assert.equal(r.tasks.length,0);assert.equal(r.reuse.roots,0)
 const h=jobs.start({n,m,workers});assert.equal(h.id,id);assert(!jobs.active)
 console.log(JSON.stringify({launched,variant,workers,pause,began,N,wall,loaded,ready,first:first-t0,span:last-first,planner,packets,busy,wait,serial,match,save,commits,alg,rss:process.resourceUsage().maxRSS,stats:r.stats},(k,v)=>typeof v==='number'?+v.toFixed(2):v))
 }finally{await jobs?.close();fs.rmSync(folder,{recursive:true,force:true,maxRetries:3})}
}
run().catch(e=>{console.error(e);process.exitCode=1})
}
