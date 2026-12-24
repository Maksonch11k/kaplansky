'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {Worker}=require('node:worker_threads'),{once}=require('node:events')
const assert=require('node:assert/strict')
const get=f=>require(path.resolve('transfer',f))
const {sha,digest}=get('verify.cjs')
const {Knowledge}=get('knowledge.cjs'),{Maintenance}=get('maintenance.cjs')
const file=path.resolve('transfer','deletions64.bin')
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'hintbench64-'))
const now=()=>performance.now(),rss=()=>process.memoryUsage.rss()/1048576
let bank,pool,worker
async function main(){
 const input=fs.createReadStream(path.resolve('transfer','knowledge.gz')).pipe(require('node:zlib').createGunzip())
 const rows=[]
 let id=0
 bank=new Knowledge(dir)
 const setid=bank.db.prepare('update facts set id=? where key=?')
 bank.db.exec('BEGIN')
 for await(const line of require('node:readline').createInterface({input})){
   if(++id%19)continue
   const [key,reason,src]=JSON.parse(line)
   const origin=process.env.MISS64==='1'?'different-origin':src
   rows.push({id,key,reason,origin,digest:digest(key,reason,origin),kind:0})
   assert(bank.write(key,reason,origin,1,null,JSON.parse(key)))
   assert.equal(setid.run(id,key).changes,1)
   if(rows.length===8192)break
 }
 bank.db.exec('COMMIT')
 input.destroy()
 pool=new Maintenance({bank},{workers:0,archive:false})
 const start=now()
 worker=new Worker(path.resolve('transfer/reduce.cjs'),{workerData:{role:'reduce',file:bank.file,ram:bank.ram.share(),bits:bank.pairBits}})
 worker.pageSerial=bank.ram.serial
 await once(worker,'online')
 const online=now()-start,t=now(),cpu=process.cpuUsage()
 const rss1=rss(),ready=get('reduce.cjs').deletionHints()
 const rss2=rss(),load=now()-t
 assert.equal(!!ready,process.env.KAP_REDUCE_HINTS!=='0')
 let ms=0,admit=0,first=0,changed=0,total=0
 const answers=[]
 for(let i=0;i<rows.length;i+=256){
   const list=rows.slice(i,i+256)
   const a=now(),msg=once(worker,'message')
   pool.give(worker,{lane:'scan',rows:list,next:0,width:list.length,tasks:new Map()})
   const [results]=await msg
   const b=now()
   if(!i)first=b-a
   ms+=b-a
   pool.finish({lane:'scan',rows:list,results,end:list.at(-1).id})
   admit+=now()-b
   for(const [j,x] of results.entries()){
     assert.notEqual(x,null)
     if(x){changed++;total+=JSON.parse(list[j].key)[1].length-JSON.parse(x.key)[1].length}
   }
   answers.push(...results)
 }
 const elapsed=now()-t,v=process.cpuUsage(cpu)
 assert.equal(changed,5305)
 assert.equal(total,6853)
 const hash=sha(JSON.stringify(answers))
 const db=sha(JSON.stringify(bank.db.prepare('select id,key,reason,origin,covered from facts order by id').all()))
 const m=pool.metrics
 console.log(JSON.stringify({miss:process.env.MISS64==='1',enabled:!!ready,online,load,first,rss:Math.round(rss2-rss1),ms,admit,elapsed,cpu:(v.user+v.system)/1000,maxrss:process.resourceUsage().maxRSS,changed,total,shortened:m.shortened,removed:m.removed,hash,db}))
}
main().catch(e=>{console.error(e);process.exitCode=1}).finally(async()=>{
 await worker?.terminate();await pool?.close();bank?.close()
 fs.rmSync(dir,{recursive:true,force:true,maxRetries:3})
})
