'use strict'
// A background worker loads the saved proofs. A separate native context
// holds a prefix when the rule eliminating it arrives via postMessage.
const path=require('node:path')
const {Worker}=require('node:worker_threads')
const {on}=require('node:events')
const fs=require('node:fs'),os=require('node:os')
const assert=require('node:assert/strict')
const {native}=require('../engine/backend.cjs')
const {Knowledge}=require('../transfer/knowledge.cjs')
const five=[0,0,1,0,1,0,2,1,0,1,2,0,2,1,2,2,3,1,2,3,1]
const two=[0,0,1,0,1,0,1,1,0]
const scoped=[3,0,1,0,1,0,1,1,2]
async function main(){
 const folder=fs.mkdtempSync(path.join(os.tmpdir(),'kap-share74-'))
 const out=new Int32Array(73)
 const id=native.index74(0,0,Int32Array.of(4,16))
 let db,w
 try{
   assert(id>0)
   db=new Knowledge(folder)
   const {fresh}=db.apply('4×16',[],[five,scoped],[],false)
   assert.equal(fresh.length,2)
   assert.equal(native.index74(2,id,out),1)
   const hit=E=>native.match74(4,16,E.length/4,0,Int32Array.from(E),out)
   assert.equal(hit(five.slice(1)),0)
   w=new Worker(path.join(__dirname,'../worker.cjs'),{workerData:{
     role:'compile74',id,n:4,m:16,file:db.file,archive:false}})
   const messages=on(w,'message',{signal:AbortSignal.timeout(30000)})
   const next=async()=> (await messages.next()).value[0]
   let msg
   do{msg=await next()}while(!msg.ready)
   assert.equal(msg.paths,1)
   assert.equal(msg.records,1)
   assert.equal(native.index74(3,id,out),1)
   assert.equal(hit(five.slice(1)),five.length)
   // Publish a second proof while its endpoints already belong to
   // the saved prefix. A running slice keeps a stable generation.
   const before=[...two.slice(1),5,7,0,3]
   assert.equal(hit(before),0)
   assert.equal(db.apply('4×16',[],[two],[],false).fresh.length,1)
   w.postMessage([two,two])
   msg=await next()
   assert.equal(msg.added,2)
   assert.equal(msg.paths,2)
   assert.equal(hit(before),0)
   assert.equal(native.index74(3,id,out),1)
   assert.equal(hit(before),two.length)
   assert.deepEqual([...out.slice(0,two.length)],two)
   assert.equal(hit(before.slice(4)),0)
   assert.equal(hit(before),two.length)
   assert.equal(hit(two.slice(1)),two.length)
   await messages.return()
   console.log('Shared proof index, scope, publication, refresh and rollback OK')
 }finally{
   if(w)await w.terminate()
   native.index74(2,0,out)
   native.index74(1,id,out)
   db?.close()
   for(const name of fs.readdirSync(folder))fs.unlinkSync(path.join(folder,name))
   fs.rmdirSync(folder)
 }
}
main().catch(e=>{console.error(e);process.exitCode=1})
