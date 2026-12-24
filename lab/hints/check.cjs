'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {Worker}=require('node:worker_threads'),{once}=require('node:events')
const assert=require('node:assert/strict')
const get=f=>require(path.resolve('transfer',f))
const meta=get('knowledge.json'),{digest}=get('verify.cjs')
const p=path.resolve('transfer','reduce.cjs')
const reload=()=>{delete require.cache[p];return require(p)}
const file=path.resolve('transfer','deletions64.bin')
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'hints64-'))
let bank,pool,worker
async function main(){
 const input=fs.createReadStream(path.resolve('transfer','knowledge.gz')).pipe(require('node:zlib').createGunzip())
 const rows=[]
 for await(const line of require('node:readline').createInterface({input})){
   const [key,reason,origin]=JSON.parse(line)
   rows.push({id:rows.length+1,key,reason,origin,digest:digest(key,reason,origin),kind:0})
   if(rows.length===128)break
 }
 input.destroy()
 const original=fs.openSync,read=fs.readSync
 let opens=0
 process.env.KAP_REDUCE_HINTS='0'
 const base=reload()
 assert.equal(base.deletionHints(),null)
 const out=rows.map(r=>base.reduce(r))
 delete process.env.KAP_REDUCE_HINTS
 for(const mode of ['absent','short','corrupt','otherArchive','deep','valid']){
   const archive=meta.sha
   let fd
   fs.openSync=function(f,...args){
     if(f!==file)return original(f,...args)
     ++opens
     if(mode==='absent')throw Error('missing hints')
     return fd=original(f,...args)
   }
   fs.readSync=function(handle,buf,...args){
     const n=read(handle,buf,...args)
     if(handle===fd){
       if(mode==='short')return n-1
       if(mode==='corrupt')buf[64]^=4
     }
     return n
   }
   if(mode==='otherArchive')meta.sha='0'.repeat(64)
   if(mode==='deep')process.env.KAP_REDUCE_DEEP='1'
   try{
     const before=opens,mod=reload()
     const data=mod.deletionHints()
     assert.equal(!!data,mode==='valid')
     assert.equal(data,mod.deletionHints())
     if(mode!=='deep')assert.deepEqual(rows.map(r=>mod.reduce(r)),out)
     assert.equal(opens-before,['otherArchive','deep'].includes(mode)?0:1)
     if(mode==='valid'){
       assert(data.buffer instanceof SharedArrayBuffer)
       assert.deepEqual(rows.map(r=>mod.reduce({...r,id:r.id+1})),out)
       assert.deepEqual(rows.map(r=>mod.reduce({...r,id:1e9})),out)
       assert.equal(mod.reduce({...rows[0],digest:'0'.repeat(64)}),undefined)
       console.log('digest, id, archive, mode and file checks OK')
     }
   }finally{
     meta.sha=archive;delete process.env.KAP_REDUCE_DEEP
     fs.openSync=original;fs.readSync=read
   }
 }
 const {Knowledge}=get('knowledge.cjs'),{Maintenance}=get('maintenance.cjs')
 bank=new Knowledge(dir)
 for(const r of rows)assert(bank.write(r.key,r.reason,r.origin,1,null,JSON.parse(r.key)))
 pool=new Maintenance({bank},{workers:0,archive:false})
 const data=get('reduce.cjs').deletionHints()
 worker=new Worker(p,{workerData:{role:'reduce',file:bank.file,ram:bank.ram.share(),bits:bank.pairBits}})
 worker.pageSerial=bank.ram.serial
 let packets=0
 const send=worker.postMessage.bind(worker)
 worker.postMessage=message=>{
   if(packets++===0)assert(message.deletions instanceof SharedArrayBuffer)
   else assert.equal(message.deletions,undefined)
   send(message)
 }
 async function scan(list){
   const msg=once(worker,'message')
   pool.give(worker,{lane:'scan',rows:list,next:0,width:list.length,tasks:new Map()})
   return (await msg)[0]
 }
 const results=await scan(rows)
 const expected=out.map((x,i)=>x.key===rows[i].key?false:x)
 assert.deepEqual(results,expected)
 assert.deepEqual(await scan(rows.map(r=>({...r,id:r.id+1}))),expected)
 // Deliberately tamper with the shared bytes *after* both integrity
 // checks. This is stronger than flipping one bit in the disk file.
 const {prove}=get('verify.cjs')
 const bad=rows.findIndex((r,i)=>{
   const [rank,R]=JSON.parse(r.key)
   return i>0&&R.length>1&&!prove(rank,[R[0]])
 })
 assert(bad>0)
 const at=32+34*bad+32,old=data.readUInt16LE(at)
 data.writeUInt16LE(32769,at)
 const tampered=await scan(rows)
 data.writeUInt16LE(old,at)
 assert(tampered[bad]&&tampered[bad].reason==='failed')
 const row=rows[bad],proof=tampered[bad]
 assert(get('reduce.cjs').covers(proof.key,row.key,0))
 assert(!get('reduce.cjs').valid({...proof,origin:row.origin,kind:0,digest:digest(proof.key,proof.reason,row.origin)}))
 assert.throws(()=>pool.finish({lane:'scan',rows,results:tampered,end:rows.length}),/Unconfirmed/)
 assert.equal(bank.db.prepare('select count(*) n from facts').get().n,rows.length)
 assert.equal(bank.db.prepare('select count(*) n from live_facts').get().n,rows.length)
 assert.equal(bank.db.prepare('select key from live_facts where id=?').get(row.id).key,row.key)
 assert.equal(pool.metrics.scan,0)
 console.log('unproved proper subset rejected, source and scan cursor intact')
 pool.finish({lane:'scan',rows,results,end:rows.length})
 assert(pool.metrics.shortened>0)
 console.log({rows:rows.length,shortened:pool.metrics.shortened,removed:pool.metrics.removed})
}
main().catch(e=>{console.error(e);process.exitCode=1}).finally(async()=>{
 await worker?.terminate();await pool?.close();bank?.close()
 fs.rmSync(dir,{recursive:true,force:true,maxRetries:3})
})
