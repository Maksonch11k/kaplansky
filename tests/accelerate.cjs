'use strict'
const assert=require('node:assert/strict')
const {slice,backend}=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const {createHash}=require('node:crypto')
const {Store,maxMemo}=require('../store.cjs')
assert.equal(backend,'native')
// Exercise the same delta compaction policy as Jobs.pump. Fresh entries
// must stay visible even after several full cycles of the FIFO.
const store=Object.create(Store.prototype)
store.rules=new Map()
store.series=[]
store.memo=new Map()
for(let i=0;i<4*maxMemo+1;i++){
  const row=[String(i),'failed','unit']
  assert(store.learn(row))
  assert(!store.learn(row))
  if(store.series.length>maxMemo*2)store.series.splice(0,store.series.length-maxMemo)
  if(i===2*maxMemo+17)store.compact()
  if(i>=maxMemo){
    assert.equal(store.memo.size,maxMemo)
    assert(!store.memo.has(String(i-maxMemo))&&store.memo.has(String(i-maxMemo+1)))
  }
}
// Use actual 5.1 cursors. Changing the export limit must leave the same
// proof state, ordinal path and stop, even with repeated calls and resets.
const t=require('../lab/live52.json')[0],{n,m,E}=t
function mark(path){return {v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')}}
function series(lean){
  native.reset()
  let cursor=mark(t.start),until=mark(t.end),calls=0,nodes=0,stores=0,cuts=0
  const trace=[]
  do{
    let offered=0
    const z=slice(n,m,E,cursor,997,{until,local:true,parallel:true,lean,lookup(){},record(){offered++}})
    assert(!z.open&&!z.samples.length&&z.done===!z.cursor)
    assert(offered<=(lean?12:512))
    cursor=z.cursor
    stores+=offered;nodes+=z.tests;cuts+=z.stats.byTail||0
    trace.push([z.tests,cursor])
    if(++calls%5===0)native.reset()
    assert(calls<60)
  }while(cursor)
  assert(cuts&&nodes>0)
  return {trace,stores}
}
const rich=series(false),lean=series(true)
assert.deepEqual(lean.trace,rich.trace)
assert(lean.stores<rich.stores)
console.log('FIFO compaction, cursor replay and proof exchange OK',rich.stores,lean.stores)
