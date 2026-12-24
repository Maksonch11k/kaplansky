'use strict'
const assert=require('node:assert/strict')
const os=require('node:os'),fs=require('node:fs'),path=require('node:path')
const {native}=require('../engine/backend.cjs')
const dense=require('../engine/dense67.cjs')
const {rule}=require('../transfer/verify.cjs')
const {minimizePairs}=require('../transfer/reduce.cjs')
const {tester}=require('../engine/proof7.cjs')
const {Store,version}=require('../store.cjs')
const {root,here}=require('./fringe.json').find(p=>p.root.dense67===17)
function run(fullLearning,backlog){
 native.reset()
 assert.equal(native.refine(Int32Array.of(1),6,new Int32Array()),1)
 const queue=new Set()
 const x=dense.slice(root,here,1024,{deferred:true,learning:true,blocks73:1,fullLearning,backlog,
   onConflict:r=>{
     const n=queue.size
     queue.add(JSON.stringify(r))
     return queue.size>n
   }})
 assert.equal(x.stats.denseQueued,queue.size)
 return {x,queue}
}
async function test(){
 const a=run(false,true),b=run(true,true),c=run(true,false)
 assert(a.queue.size===0&&b.queue.size>64)
 assert.deepEqual(b.queue,c.queue)
 assert.deepEqual(a.x.cursor,b.x.cursor)
 assert.equal(a.x.open,b.x.open)
 const rules=new Map()
 for(const key of b.queue){
   const p=minimizePairs(JSON.parse(key))
   if(p){assert(rule(p));rules.set(JSON.stringify(p),p)}
 }
 assert(rules.size>32)
 native.reset()
 // The generic tree must not report a conflict as a proof. Large row
 // counts may only submit this window for an unconditional proof.
 for(const n of [3,12,1000]){
   const proposed=[]
   const reject=tester(n,10,Int32Array.of(0,1,0,1,0,1,1,2),{},{
     learning:true,fullLearning:true,onConflict:r=>proposed.push(r)})
   reject.propose(2)
   assert.deepEqual(proposed,[[n===3?3:0,0,1,0,1,0,1,1,2]])
 }
 process.env.KAP_BANK_LIMIT='1'
 process.env.KAP_KNOWLEDGE_RAM='full'
 const folder=fs.mkdtempSync(path.join(os.tmpdir(),'kap-learning73-'))
 let s
 try{
   s=new Store(folder)
   const r={id:'cap',n:10,m:10,lazy72:true,generated:0,total:null,tests:0,tasks:[],
     done:0,open:0,status:'paused',version,reuse:{saved:0},knowledgeLimit:1}
   const [first,...rest]=rules.values()
   s.save(r,[],[],null,[first])
   const clean=s.load().get(r.id)
   assert(!clean.knowledgeLimit)
   s.save(clean,[],[],null,rest,[],[...b.queue,...b.queue])
   const check=()=>{
     const k=s.bank.info()
     assert(k.pairs>=rules.size&&k.pairs<=rules.size+k.general)
     for(const key of rules.keys())assert(s.bank.has.get(key))
     assert(k.ram.full&&k.ram.limitMiB===null)
     assert.equal(k.ram.records,k.pairs+k.systems)
     assert.equal(s.bank.pendingCount,b.queue.size)
     assert.equal(s.bank.db.prepare('PRAGMA temp_store').get().temp_store,2)
     assert(!s.load().get(r.id).knowledgeLimit)
   }
   check()
   await s.close();s=new Store(folder)
   check()
   console.log('Full learning with a backlog and a legacy cap, checkpoint restored',b.queue.size,rules.size)
 }finally{
   if(s)await s.close()
   for(const name of fs.readdirSync(folder)){
     const f=path.join(folder,name)
     if(fs.statSync(f).isFile())fs.unlinkSync(f)
   }
   fs.rmdirSync(folder)
 }
}
test().catch(e=>{console.error(e);process.exitCode=1})
