'use strict'
// A short, repeatable maintenance-only run on the historical package.
const {createApp}=require('../server.cjs')
const {setTimeout:delay}=require('node:timers/promises')
const os=require('node:os'),fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const folder=fs.mkdtempSync(path.join(os.tmpdir(),'kap-mini-bench-'))
const workers=Number(process.argv[2]||2)
;(async()=>{
let app
try {
 app=await createApp({port:0,folder,minWorkers:workers})
 const t=performance.now()
 for(let i=0;i<6;i++){
   await delay(5000)
   const r=app.jobs.reduction.info()
   const msg={elapsed:(performance.now()-t)/1000,r,rss:process.memoryUsage().rss}
   console.log(JSON.stringify(msg))
   if(r.error)throw Error(r.error)
 }
 const db=app.store.bank.db
 const {n}=db.prepare('select count(*) as n from live_facts').get()
 const ram=app.store.bank.info().ram
 if(ram.full)assert.equal(n,ram.records)
 assert.equal(0,db.prepare('select count(*) as n from facts a LEFT JOIN facts b ON a.covered=b.id WHERE a.covered IS NOT NULL AND (b.id IS NULL OR b.kind!=a.kind)').get().n)
 console.log(JSON.stringify({active:n,ram}))
}finally{
 if(app)await app.close()
 for(const f of fs.readdirSync(folder))fs.unlinkSync(path.join(folder,f))
 fs.rmdirSync(folder)
}
})().catch(e=>{console.error(e);process.exitCode=1})
