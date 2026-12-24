'use strict'
// Replay the entire pool from the pause before 7.3.2. The old search
// fixes a right boundary. The other run must reach that exact boundary.
// No access to a writable production database or to the learned rules.
const {DatabaseSync}=require('node:sqlite')
const {resolve}=require('node:path')
const {createHash}=require('node:crypto')
const {readFileSync}=require('node:fs')
const assert=require('node:assert/strict')
const dense=require('../engine/dense67.cjs')
const {Worker,isMainThread,workerData,parentPort}=require('node:worker_threads')
const limit=400000,batch=8192
function snapshot(){
 const f=resolve('state/before-732.sqlite')
 assert.equal(createHash('sha256').update(readFileSync(f)).digest('hex'),'147f36905070bb2b4867070428420aa4717ea0c2726a589e9bdedc870ff93dcb')
 const db=new DatabaseSync('file:'+f+'?immutable=1',{readOnly:true})
 const r=JSON.parse(db.prepare('select rec from runs').get().rec)
 db.close()
 assert.equal(r.n,10)
 assert.equal(r.m,10)
 assert.equal(r.workers,6)
 const tasks=r.tasks.slice().sort((x,y)=>x.index-y.index).slice(0,r.workers)
 assert.deepEqual(tasks.map(t=>t.index+1),[16,18,26,27,28,29])
 return tasks
}
function run(task,blocks73,until){
 const part=task.parts[0]
 assert.equal(task.parts.length,1)
 assert.equal(part.until,null)
 let cursor=part.cursor,done=false,tests=0,trials=0,stops=0,support=0,checks=0,closures=0
 const start=performance.now()
 while(!done&&tests<limit+(blocks73?1:0)){
   const size=Math.min(batch,limit+(blocks73?1:0)-tests)
   const x=dense.slice(task.edges,cursor,size,{deferred:true,until,blocks73})
   assert(!x.open)
   assert(x.done||x.tests>0)
   tests+=x.tests
   trials+=x.stats.trials73
   stats(x.stats)
   cursor=x.cursor
   done=x.done
 }
 function stats(s){
   checks+=s.checks73
   stops+=s.timeouts73
   support+=s.bySupport
   closures+=s.byBlocks73+s.byEquations73+s.byForest73
 }
 const ms=+(performance.now()-start).toFixed(2)
 return {ms,tests,done,checks,closures,trials,stops,support,cursor:cursor||null}
}
function compare(t){
 const base=run(t,0,null)
 const now=run(t,1,base.cursor)
 assert(now.done)
 return {id:t.index+1,finishedRoot:base.done,base,now}
}
if(!isMainThread){
 for(const t of workerData){
   const x=compare(t)
   console.error(x.id,x.base.ms,x.now.ms,x.now.tests,x.now.closures)
   parentPort.postMessage(x)
 }
}else{
 const tasks=snapshot(),rows=[]
 const pool=[0,1].map(i=>new Promise((resolve,reject)=>{
    const w=new Worker(__filename,{workerData:tasks.filter((_,k)=>k%2===i)})
    w.on('message',x=>rows.push(x))
    w.on('error',reject)
    w.on('exit',c=>c?reject(Error('worker '+c)):resolve())
 }))
 Promise.all(pool).then(()=>{
   assert.equal(rows.length,tasks.length)
   rows.sort((a,b)=>a.id-b.id)
   const sum=(v,k)=>+rows.reduce((s,x)=>s+x[v][k],0).toFixed(2)
   const report={node:process.version,platform:process.platform,version:require('../package.json').version,limit,batch,
     base:{tests:sum('base','tests'),ms:sum('base','ms')},now:{tests:sum('now','tests'),ms:sum('now','ms')},
     faster:rows.filter(r=>r.base.ms>r.now.ms).map(t=>t.id)}
   console.log(JSON.stringify({report,rows},null,2))
 }).catch(e=>{console.error(e);process.exitCode=1})
}
