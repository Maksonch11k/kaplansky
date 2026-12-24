'use strict'
// Replay proposed conflicts after reconfiguration and a failed commit.
// No user queue, imported knowledge or network required.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {setTimeout:delay}=require('node:timers/promises')
const assert=require('node:assert/strict')
const {Knowledge,pairTag,maybe,bitWords}=require('../transfer/knowledge.cjs')
const {Maintenance,maxWorkers}=require('../transfer/maintenance.cjs')
const {native}=require('../engine/backend.cjs')
const {archiveRow,valid}=require('../transfer/reduce.cjs')
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap63-pipe-'))
const workers=Math.min(3,maxWorkers())
let bank,pool
function tags(){
  // Ensure rank changes and invalid partial refreshes cannot introduce
  // a new lesson. A successful empty refresh must clear prior winners.
  const lesson=Int32Array.of(4,2,1,1,1, 4,2,1,1,-1)
  assert.equal(native.teach(lesson),2)
  assert.equal(native.teach(lesson),2)
  assert.equal(native.teach(lesson.subarray(0,8)),-1)
  assert.equal(native.teach(new Int32Array()),0)
  assert.equal(native.teach(Int32Array.of(4,2,1,1,3)),0)
  assert.equal(native.refine(new Int32Array(2),7,new Int32Array()),-1)
  assert.equal(native.refine(new Int32Array(2),8,new Int32Array()),-1)
  native.reset()
  const hints=new Int32Array(bitWords).fill(-1),out=new Int32Array(1<<18)
  native.hints(hints)
  for(const scope of [0,5]){
    const a=Int32Array.of(scope,0,1,0,1,1,2,2,0,2,3,3,2,3,4,0,4,2,0,1,4,3,1,1,3)
    const n=(a.length-1)/4
    function all(shapes){
      const ids=[]
      for(let m=1;m<(1<<n);m++){
        if(!(m&(m-1))||(!scope&&m===(1<<n)-1))continue
        const rows=new Map(),cols=new Map(),b=[0]
        for(let i=0;i<n;i++)if(m&(1<<i))for(let j=0;j<4;j++){
          const map=j>=2?rows:cols
          const x=a[1+4*i+j]
          if(!map.has(x))map.set(x,map.size)
          b.push(map.get(x))
        }
        if(!shapes||shapes[rows.size*37+cols.size]&(1<<((b.length-1)/4)))ids.push(pairTag(b))
      }
      return ids
    }
    function check(shapes){
      const k=native.refine(a,3,out)
      assert(k>=0)
      assert.deepEqual(Array.from(out.slice(0,k)),all(shapes))
    }
    const shapes=new Int32Array(37*37)
    for(const mask of [-1,0,8,52,64]){
      shapes.fill(mask)
      assert.equal(native.refine(shapes,7,out),1)
      check(shapes)
    }
  }
  native.reset()
}
async function run(){
  assert(workers>0)
  tags()
  bank=new Knowledge(dir)
  require('../transfer/archive.cjs').attach(native)
  // Unique valid raw entries. Some require all rows, some generalize.
  const keys=new Set()
  for(let i=0;keys.size<2317;i++)keys.add(archiveRow(i).key)
  bank.apply('test',[],[],[],false,[...keys])
  const pending=()=>bank.db.prepare('select count(*) as n from reduce_pending').get().n
  assert.equal(pending(),keys.size)
  pool=new Maintenance({bank},{workers:0,archive:false})
  let stopped=false,attempted=false,ahead=0
  const prefetch=pool.prefetch.bind(pool),finish=pool.finish.bind(pool)
  pool.prefetch=front=>{
    prefetch(front)
    if(pool.ahead)++ahead
  }
  pool.finish=wave=>{
    if(!attempted){
      attempted=true
      bank.db.exec("CREATE TEMP TRIGGER fail63 BEFORE INSERT ON reduce_state BEGIN SELECT RAISE(ABORT,'forced rollback'); END")
      assert.throws(()=>finish(wave),/forced rollback/)
      bank.db.exec('DROP TRIGGER fail63')
      assert.equal(bank.recentConflicts.size,0)
      assert.equal(bank.pendingCount,pending())
      assert.equal(keys.size,pending())
    }
    finish(wave)
    if(!stopped){
      stopped=true
      setImmediate(()=>{pool.configure(0);pool.configure(workers)})
    }
  }
  pool.configure(workers)
  const end=Date.now()+60000
  while(!pool.error&&Date.now()<end&&(bank.pendingCount||pool.info().remaining||pool.info().state!=='idle'))await delay(15)
  const s=pool.info()
  assert(!pool.error,JSON.stringify(s))
  assert(attempted&&stopped&&ahead)
  assert.equal(s.incoming,keys.size)
  assert.equal(s.pending,0)
  assert.equal(pending(),0)
  assert(s.reusedMinima>0)
  const row=bank.db.prepare('SELECT * FROM live_facts WHERE kind=1 LIMIT 1').get()
  assert(valid(row))
  assert(maybe(bank.pairBits,row.tag))
  bank.apply('test',[],[],[],false,[...keys])
  assert.equal(pending(),0)
  await pool.close();pool=null
  bank.close()
  bank=new Knowledge(dir)
  assert(maybe(bank.pairBits,row.tag))
  assert.equal(pending(),0)
  assert.equal(bank.recentConflicts.size,0)
  console.log('Reconfiguration, rollback, subset tags, pending, restored filter OK',s.incoming,s.reusedMinima)
}
run().catch(e=>{console.error(e);process.exitCode=1}).finally(async()=>{
  await pool?.close();bank?.close()
  for(const f of fs.readdirSync(dir))fs.unlinkSync(path.join(dir,f))
  fs.rmdirSync(dir)
})

