'use strict'
const assert=require('node:assert/strict')
const {slice,backend}=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const {createHash}=require('node:crypto')
assert.equal(backend,'native')
let replay=0,probes=0,cached=0,cuts=0
for(const t of require('../lab/live53.json').filter(t=>[61,37,5,7].includes(t.key)||t.n===5&&t.i===9)){
  const {n,m,E}=t
  const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
  const start=mark(t.start),until=mark(t.end)
  const run=(cursor,k,enhance)=>{
    const summary={}
    const z=slice(n,m,E,cursor,k,{local:true,until,enhance,summary})
    assert.equal(z.done,z.cursor===null)
    assert(!z.open&&!z.samples.length)
    const s=z.stats
    if(!enhance)assert(!s.byPacking&&!s.packingChecks&&!s.packingProbes&&!s.packingHits)
    if(s.byPacking){
      assert(summary.maxFull===m&&!summary.wide)
      assert(s.byPacking<=s.packingChecks&&s.byPacking<=s.byMap)
      cuts+=s.byPacking
    }
    cached+=s.packingHits||0;probes+=s.packingProbes||0
    return z
  }
  native.reset()
  assert(run(start,300000,false).done)
  native.reset()
  assert(run(start,300000,true).done)
  let cursor=start,calls=0
  do{
    assert(++calls<2000)
    if(calls%13===0)native.reset()
    const empty=slice(n,m,E,cursor,1,{local:true,until:cursor})
    assert(empty.done&&!empty.tests&&!empty.open)
    assert(!empty.stats.byPacking&&!empty.stats.packingChecks&&!empty.stats.packingProbes)
    const z=run(cursor,63+calls%41,calls%3!==0)
    if(z.cursor)assert.notDeepEqual(cursor,z.cursor)
    cursor=z.cursor
    replay++
  }while(cursor)
}
assert(cuts>0&&cached>0&&probes>0)
console.log('Mixed replay, packing cuts, cache hits, probes',replay,cuts,cached,probes)
