'use strict'
const assert=require('node:assert/strict')
const {slice,backend}=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const {createHash}=require('node:crypto')
assert.equal(backend,'native')
let checked=0,cuts=0,cached=0,probes=0
for(const t of require('../lab/tails.json')){
  const {n,m,E}=t
  const path=p=>({v:4,path:p,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,p])).digest('hex')})
  const start=path(t.start),until=path(t.end)
  const run=(cursor,k,tail)=>{
    const summary={}
    const z=slice(n,m,E,cursor,k,{local:true,until,tail,summary})
    assert.equal(z.done,z.cursor===null)
    assert(!z.open&&!z.samples.length)
    const s=z.stats
    if(!tail)assert(!s.byTail&&!s.tailChecks&&!s.tailProbes&&!s.tailHits)
    if(s.byTail){
      assert(summary.maxFull===m&&!summary.wide)
      assert(s.byTail<=s.tailChecks&&s.byTail<=s.byMap)
      cuts+=s.byTail
    }
    cached+=s.tailHits||0;probes+=s.tailProbes||0
    return z
  }
  native.reset()
  assert(run(start,100000,false).done)
  assert(run(start,100000,true).done)
  let cursor=start,calls=0
  do{
    assert(++calls<2000)
    if(calls%17===0)native.reset()
    const empty=slice(n,m,E,cursor,1,{local:true,until:cursor})
    assert(empty.done&&!empty.tests)
    const z=run(cursor,127+calls%71,calls%3!==0)
    if(z.cursor)assert.notDeepEqual(cursor,z.cursor)
    cursor=z.cursor
  }while(cursor)
  checked++
}
assert(checked===8&&cuts>0&&cached>0&&probes>0)
console.log('Tail branches, mixed replay, cuts, cache hits, probes',checked,cuts,cached,probes)
// A fast new run must not disappear behind a previous stopped run with
// the same (millisecond precision) timestamp in the offline dashboard.
{
  const {Jobs}=require('../jobs.cjs')
  const jobs=new Jobs({load:()=>new Map(),save:()=>{},snapshot:()=>{},memo:new Map(),compact:()=>{}})
  const a=jobs.start({n:4,m:6}),b=jobs.start({n:3,m:8})
  jobs.runs.get(a.id).updatedAt=jobs.runs.get(b.id).updatedAt
  assert.equal(jobs.state().run.id,b.id)
  assert.equal(jobs.state(a.id).run.id,a.id)
}
