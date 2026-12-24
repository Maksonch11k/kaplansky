'use strict'
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const assert=require('node:assert/strict')
const {native}=require('../engine/backend.cjs')
const {slice}=require('../engine/turbo.cjs')
const {Hot}=require('../transfer/hot.cjs')
const {attach}=require('../transfer/archive.cjs')
const {Knowledge,Reader}=require('../transfer/knowledge.cjs')
const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'kap-banks-test-'))
let bank,reader
try{
  const {n,m,E,from,until}=require('../lab/hold63.json')[1]
  const hot=new Hot({prepare:()=>({all:()=>[]})})
  const archive=require('node:zlib').gunzipSync(fs.readFileSync(path.join(__dirname,'../transfer/knowledge.gz')))
  for(const row of archive.toString().trim().split('\n')){
    const [key,reason,,,parents]=JSON.parse(row)
    if(reason!=='pair')hot.add(key,parents)
  }
  const {words,keys}=hot.snapshot()
  // An actual unresolved three-relator trial taken from hold63.
  // It is a valid candidate key, but it must never earn a credit.
  const unresolved=Int32Array.of(2,3,6,1,-2,1,1,2,1,8,-2,1,2,1,2,-1,-2,-1,10,2,-1,-1,-2,-1,2,1,1,-2,1)
  assert.equal(native.reprove(unresolved),0)
  const run=mode=>{
    native.reset();attach(native)
    const privateLesson=new Int32Array(new SharedArrayBuffer(words.byteLength+4+unresolved.byteLength))
    privateLesson[0]=unresolved.length
    privateLesson.set(unresolved,1)
    privateLesson.set(words,1+unresolved.length)
    assert(native[mode](privateLesson)>0)
    privateLesson.fill(-1)
    assert.equal(native[mode](Int32Array.of(7,2,1,1,1)),-1)
    const rows=[]
    const out=slice(n,m,E,from,65536,{until,local:true,record(){},onCredit(id,hits,cells){
      assert(id>0&&keys[id-1]); rows.push([id,hits,cells])
    }})
    assert(out.done&&!out.open&&rows.length)
    return {tests:out.tests,direct:out.stats.directTrials,rows}
  }
  const a=run('teach'),b=run('prepareLessons')
  assert.deepEqual(b,a)
  assert.equal(native.prepareLessons(Int32Array.of(4,2,1,1,3)),0)
  assert.equal(native.prepareLessons(Int32Array.of(4,2,1,2147483647,1)),0)
  assert.equal(native.prepareLessons(Int32Array.of(4,2,1,1,-2147483648)),0)
  assert.equal(native.prepareLessons(new Int32Array()),0)
  native.reset()
  const key='[2,[[1]]]'
  bank=new Knowledge(tmp)
  bank.apply('test',[[key,'solvable','test']],[],[],false)
  bank.close();bank=null
  const p=require('node:sqlite').StatementSync.prototype
  const arrays=p.setReturnArrays
  for(const old of [true,false]){
    try{
      if(old)p.setReturnArrays=undefined
      for(const ram of ['full','off']){
        process.env.KAP_KNOWLEDGE_RAM=ram
        bank=new Knowledge(tmp)
        reader=new Reader(bank.share())
        assert(reader.get(key,2,[[1]]))
        assert.equal(reader.sqlReads,+(ram==='off'))
        reader.close();reader=null
        bank.close();bank=null
      }
    }finally{if(arrays)p.setReturnArrays=arrays}
  }
  console.log('Deferred lessons agree with eager proofs, private copy and rollback OK',keys.length,b.rows.length)
}finally{
  reader?.close();bank?.close();fs.rmSync(tmp,{recursive:true,force:true})
}
