'use strict'
// A repeat archive pass checks for a proof supplied by newer rules.
// No replacement is a normal result and must not interrupt the batch.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const assert=require('node:assert/strict')
const {Knowledge}=require('../transfer/knowledge.cjs')
const {Maintenance}=require('../transfer/maintenance.cjs')
const {setTimeout:delay}=require('node:timers/promises')
async function test(mode){
  process.env.KAP_KNOWLEDGE_RAM=mode
  const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-revisit-'))
  let bank,worker,pool
  try{
    bank=new Knowledge(tmp)
    const {file,bits,ram,reads}=bank.share()
    worker=new Worker(path.join(__dirname,'../transfer/reduce.cjs'),{
      workerData:{role:'reduce',file,bits,ram,reads}})
    for(let i=0;i<2;i++){
      const reply=once(worker,'message')
      worker.postMessage({lane:'archive',rows:[0,1,2,3],revisit:true})
      const [batch]=await reply
      assert.equal(batch.length,4)
      assert.equal(batch[0],false)
      assert(batch.every(result=>result===false||result===null))
    }
    await worker.terminate();worker=null
    // Reopen a completed archive after a new pair is learned. Ensure
    // a negative result advances the saved cursor and keeps the pool up.
    pool=new Maintenance({bank},{workers:0,batch:4})
    pool.metrics.archive=pool.info().archiveSize
    pool.metrics.archiveRounds=1
    pool.metrics.archivePairs=0
    bank.apply('test',[],[[0,0,1,0,1,0,1,1,0]],[],false)
    assert.equal(bank.info().pairs,1)
    pool.configure(1)
    const until=Date.now()+15000
    while(Date.now()<until){
      const m=pool.info()
      if(m.error)throw Error(m.error)
      if(m.archive>4&&m.archive<m.archiveSize)break
      await delay(10)
    }
    const m=pool.info()
    assert(m.archive>4&&m.archive<m.archiveSize)
    assert.equal(m.workers,1)
    assert.equal(m.error,null)
    await pool.close();pool=null
    const saved=JSON.parse(bank.db.prepare('SELECT data FROM reduce_state WHERE id=1').get().data)
    assert.equal(saved.archive,m.archive)
    assert.equal(saved.archiveRounds,1)
    console.log('Repeat archive pass, missing replacement and durable cursor OK',mode,m.archive)
  }finally{
    await worker?.terminate()
    await pool?.close()
    bank?.close()
    for(const f of fs.readdirSync(tmp))fs.unlinkSync(path.join(tmp,f))
    fs.rmdirSync(tmp)
  }
}
async function run(){
  await test('full')
  await test('off')
}
run().catch(e=>{console.error(e);process.exitCode=1})
