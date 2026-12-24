'use strict'
const assert=require('node:assert/strict')
const {slice,backend}=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const {createHash}=require('node:crypto')
assert.equal(backend,'native')
let rules=0,trials=0,proofs=0,calls=0
for(const t of [...require('../lab/live55.json'),...require('../lab/tune55.json')]){
  const {n,m,E}=t
  const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
  const start=mark(t.start),until=mark(t.end)
  native.reset()
  let cursor=start
  do{
    const summary={}
    const check=slice(n,m,E,cursor,1,{local:true,until:cursor})
    assert(check.done&&!check.tests&&!check.open&&!check.stats.directTrials)
    const z=slice(n,m,E,cursor,397,{local:true,until,summary})
    assert(!z.open&&!z.samples.length)
    assert.equal(z.done,z.cursor===null)
    assert(z.tests>0)
    if(z.cursor)assert.notDeepEqual(cursor,z.cursor)
    cursor=z.cursor
    let a=z.stats.directTrials||0,b=z.stats.directProofs||0
    assert(b<=a&&a<=(z.stats.tailProbes||0))
    if(z.stats.byTail)assert(summary.maxFull===m&&!summary.wide)
    rules+=z.stats.overlapRules||0
    trials+=a;proofs+=b
    if(++calls%17===0)native.reset()
    assert(calls<2000)
  }while(cursor)
}
assert(rules>0&&proofs>0&&trials>proofs)
console.log('Extra words / direct coset trials / certificates / slices',rules,trials,proofs,calls)
