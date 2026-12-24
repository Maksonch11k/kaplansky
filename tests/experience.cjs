'use strict'
const {native}=require('../engine/backend.cjs')
const {Knowledge,Reader,tag,maybe,pairTag,verified}=require('../transfer/knowledge.cjs')
const {digest}=require('../transfer/verify.cjs')
const {Generalizer}=require('../transfer/generalize.cjs')
const {slice}=require('../engine/turbo.cjs')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const fs=require('node:fs'),path=require('node:path'),os=require('node:os')
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'kap-learning6-'))
const pack=R=>JSON.stringify([2,R])
let bank,reader
try{
  native.reset()
  // Nontrivial common antecedent. Check both the group proof and a
  // counterexample: an empty intersection is never a proof.
  const miner=new Generalizer()
  const b={left:20}
  const a=pack([[1],[1,2]]),c=pack([[1],[2,2,1]])
  assert.equal(miner.add(a,0,b),undefined)
  const broad=miner.add(c,0,b)
  assert.equal(broad.key,pack([[1]]))
  assert.equal(miner.add(pack([[2,2]]),0,b),undefined)
  const one=[0,0,1,0,1,0,1,1,0]
  const u=[...one,0,2,2,1],v=[...one,0,2,2,0]
  assert.equal(miner.add(JSON.stringify(u),1,b),undefined)
  assert.equal(miner.add(JSON.stringify(v),1,b).key,JSON.stringify(one))
  bank=new Knowledge(dir)
  const data=bank.apply('5x12',[[a,'failed','5x12'],[c,'failed','5x12']],[u,v])
  assert.equal(data.out.general,2)
  assert.equal(bank.info().pairs,3)
  assert.equal(bank.info().systems,3)
  const prior=bank.info().systems
  bank.apply('5x12',[[c,'failed','5x12']],[])
  assert.equal(bank.info().systems,prior)
  bank.apply('4x15',[],[],[[broad.key,3,121,false],[JSON.stringify(one),7,104,true]])
  assert.equal(bank.info().uses,10)
  assert.equal(bank.info().across,10)
  assert.equal(bank.info().generalHits,10)
  const first=bank.leaders()
  assert(first.length===2&&first.every(x=>x.score>=100*x.hits+x.cells))
  const invalid=JSON.stringify([0,0,1,0,1,0,1,1,2])
  assert(!verified({key:invalid,kind:1,reason:'pair',digest:digest(invalid,'pair','test'),origin:'test'}))
  bank.close()
  bank=new Knowledge(dir)
  assert.deepEqual(bank.leaders(),first)
  const info=bank.share()
  assert(maybe(info.bits,tag(2,[[1]]))&&maybe(info.bits,pairTag(one)))
  reader=new Reader(info)
  assert(reader.get(broad.key,2,[[1]]))
  assert(reader.subset(2,[[1],[1,2,2,2,2]]))
  assert(reader.load(pairTag(one),40)>0)
  assert.equal(reader.load(pairTag(one),40),0)
  reader.close();reader=null
  assert.equal(native.teach(Int32Array.from([7,3,1,1,1])), -1)
  assert.equal(native.teach(Int32Array.from([4,3,1,1,0])),0)
  // Cold lookup only. Capture real templates and query them in a fresh
  // native context with no delta and no archive installed.
  native.reset()
  const t=require('../lab/live55.json')[7],{n,m,E}=t
  const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
  const start=mark(t.start),until=mark(t.end),rules=[],systems=[]
  const firstRun=slice(n,m,E,start,65536,{local:true,until,onRule:p=>rules.push(p),
    record:(rank,R,reason)=>systems.push([JSON.stringify([rank,R]),reason,'5x12'])})
  assert(firstRun.done&&!firstRun.open&&rules.length&&systems.length)
  bank.apply('5x12',systems,rules)
  native.reset()
  reader=new Reader(info)
  let pulls=0,hits=0,early=0,nativeHits=0
  const second=slice(n,m,E,start,65536,{local:true,until,onRule(){},
    onPull:(t,n)=>{const k=reader.load(t,n);if(k)pulls++;return k},
    onUse:r=>{assert(Array.isArray(r));hits++},
    early:(rank,R)=>{const v=reader.get(JSON.stringify([rank,R]),rank,R);if(v)early++;return v?.[0]},
    onCredit:(id,count)=>{assert(reader.keys[id]);nativeHits+=count}})
  assert(second.done&&!second.open&&pulls>0&&hits>0&&early+nativeHits>0)
  console.log('Intersections, replay, priority, cold lookup, transfers OK',{pulls,hits,early,nativeHits})
}finally{
  reader?.close();bank?.close()
  for(const name of fs.readdirSync(dir))fs.unlinkSync(path.join(dir,name))
  fs.rmdirSync(dir)
}
