'use strict'
// A complete, up-to-date view can be used without access to the DB file.
// A new page that has not been published to a worker must use the backup.
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const {Knowledge,Reader,pairTag,tag}=require('../transfer/knowledge.cjs')
const {Subsets,indexWord}=require('../transfer/reduce.cjs')
const {Ram,View,hashWord}=require('../transfer/ram.cjs')
const {native}=require('../engine/backend.cjs')
const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-read-'))
process.env.KAP_KNOWLEDGE_RAM='full'
let bank,reader,late,stale
try{
  bank=new Knowledge(tmp)
  const one=[0,0,1,0,1,0,1,1,0], p=JSON.stringify(one), host=[...one,0,2,2,1]
  const short=JSON.stringify([2,[[1]]]), long=JSON.stringify([2,[[1],[1,2]]])
  const empty=bank.share()
  late=new Reader(empty)
  stale=new Subsets(empty.file,empty.bits,empty.ram,empty.reads)
  bank.apply('test',[[short,'solvable','test']], [one],[],false,['a','a','b'])
  assert.equal(bank.pendingCount,2)
  assert(late.get(short,2,[[1]]))
  assert.equal(late.sqlReads,1)
  assert.equal([...stale.bucket(pairTag(one),1,0)][0].key,p)
  assert.equal(stale.sqlBuckets,1)
  assert.equal(bank.info().ram.sqlSearch,1)
  assert.equal(bank.info().ram.sqlCoverage,1)
  late.refresh(bank.ram.delta(0))
  assert(late.get(short,2,[[1]]))
  assert.equal(late.sqlReads,1)
  bank.hot.next=0
  const info=bank.share()
  assert(info.lesson.keys.includes(short))
  const forbidden=path.join(tmp,'nonexistent','knowledge.sqlite')
  reader=new Reader({...info,file:forbidden})
  const fast=new Subsets(forbidden,info.bits,info.ram,info.reads)
  native.hints(info.bits)
  assert.equal(fast.search({key:JSON.stringify(host),kind:1,origin:'test',reason:'pair',
    digest:require('../transfer/verify.cjs').digest(JSON.stringify(host),'pair','test')}).key,p)
  bank.ram.indexWord(short,tag(2,[[1]]),...indexWord(short))
  assert.equal([...fast.options({key:long,kind:0})].some(row=>row.key===short),true)
  bank.apply('test',[[long,'solvable','test']],[],[[short,2,3,false]],false)
  bank.hot.next=0
  const lesson=bank.lesson(info.lesson.id)
  assert(lesson.keys.includes(long))
  reader.refresh(null,lesson)
  assert.equal(bank.lesson(lesson.id),undefined)
  assert(reader.load(pairTag(one),4)>0)
  assert(reader.get(long,2,[[1],[1,2]]))
  assert.equal(reader.sqlReads+fast.sqlBuckets,0)
  assert.equal(reader.db,undefined)
  assert.equal(fast.db,undefined)
  assert.equal(bank.info().ram.sqlSearch,1)
  assert.equal(bank.info().ram.sqlCoverage,1)
  // Large collision lists may not be truncated during coverage.
  const ram=new Ram('16'),digest='0'.repeat(64),h=hashWord('word')
  for(let i=0;i<42;i++){
    ram.push('p'+i,1,'pair','test',digest,33,i%2?7:0,null,true)
    ram.push('s'+i,0,'failed','test',digest,33,0,i%3?'2:word':null,true)
    ram.indexWord('s'+i,33,2,h,i+1)
  }
  const v=new View(ram.share())
  assert.equal([...v.candidates(33,1,7)].length,42)
  assert.equal([...v.candidates(33,1,5)].length,21)
  assert.equal([...v.candidates(h,0,2,36)].length,35)
  assert.equal([...v.candidates(h,0,3,36)].length,0)
  assert(v.find(h,2).every(r=>+r.key.slice(1)%3!==0))
  ram.close()
  console.log('RAM search, uncapped coverage, hot updates, stale page fallback and SQL counters OK')
}finally{
  late?.close();reader?.close();stale?.db?.close();bank?.close()
  for(const name of fs.readdirSync(tmp))fs.unlinkSync(path.join(tmp,name))
  fs.rmdirSync(tmp)
}
