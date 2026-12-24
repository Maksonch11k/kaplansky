'use strict'
// Move periodic WAL copying off the coordinator. Commits on both writers
// still use synchronous=FULL. A PASSIVE checkpoint never waits for readers.
const {workerData,parentPort,Worker}=require('node:worker_threads')
const {DatabaseSync}=require('node:sqlite')
const fs=require('node:fs')
const resources=require('./resources.cjs')
const threshold=2*1024*1024
const period=750

function run(){
  const dbs=workerData.files.map(file=>{
    const db=new DatabaseSync(file)
    db.exec('PRAGMA busy_timeout=0; PRAGMA synchronous=FULL')
    return db
  })
  function drain(){
    const at=performance.now()
    const rows=dbs.map(db=>db.prepare('PRAGMA wal_checkpoint(PASSIVE)').get())
    parentPort.postMessage({rows,ms:Math.round(performance.now()-at)})
  }
  parentPort.once('message',()=>{
    clearInterval(timer)
    for(const db of dbs)db.close()
  })
  const timer=setInterval(drain,period)
  drain()
}

class Checkpoints {
  constructor(store){
    this.writers=[store.db,store.bank.db]
    this.files=[store.file,store.bank.file]
    this.mode='off'
    this.cycles=0
    if(process.env.KAP_BACKGROUND_WAL==='0')return
    this.mode='waiting'
    this.timer=setInterval(()=>this.poll(),period)
    this.timer.unref()
  }
  poll(){
    if(this.mode!=='waiting')return
    try{
      const enough=this.files.some(file=>fs.statSync(file+'-wal',{throwIfNoEntry:false})?.size>=threshold)
      if(!enough||resources.pressure()!=='ok')return
      clearInterval(this.timer)
      this.mode='starting'
      const worker=this.worker=new Worker(__filename,{workerData:{role:'checkpoint',files:this.files}})
      this.exited=new Promise(resolve=>worker.once('exit',code=>{
        this.worker=null
        if(!this.closed&&!this.error)this.fallback(Error('Checkpoint worker exited '+code))
        resolve()
      }))
      worker.on('error',e=>this.fallback(e))
      worker.on('message',({rows,ms})=>{
        if(this.closed||this.error)return
        try{
          if(!this.cycles){
            // Keep a finite safety limit even when the background thread
            // is descheduled or a reader pins the WAL for a long time.
            this.normal=this.writers.map(db=>db.prepare('PRAGMA wal_autocheckpoint').get().wal_autocheckpoint)
            for(const db of this.writers)db.exec('PRAGMA wal_autocheckpoint=4096')
            this.mode='background'
          }
          ++this.cycles
          this.rows=rows
          this.ms=ms
        }catch(e){this.fallback(e)}
      })
      worker.unref()
    }catch(e){this.fallback(e)}
  }
  fallback(e){
    if(this.closed||this.error)return
    clearInterval(this.timer)
    this.mode='fallback'
    this.error=e.message
    if(this.normal)this.writers.forEach((db,i)=>db.exec('PRAGMA wal_autocheckpoint='+this.normal[i]))
    console.warn('Using SQLite automatic checkpoints.',this.error)
    this.worker?.postMessage('close')
  }
  info(){
    return {mode:this.mode,cycles:this.cycles,ms:this.ms,runs:this.rows?.[0],knowledge:this.rows?.[1],error:this.error}
  }
  async close(){
    clearInterval(this.timer)
    this.closed=true
    if(this.worker){
      this.worker.ref()
      this.worker.postMessage('close')
      await this.exited
    }
  }
}

if(workerData?.role==='checkpoint')run()
module.exports={Checkpoints}
