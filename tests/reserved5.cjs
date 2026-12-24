'use strict'
const path=require('node:path'), assert=require('node:assert/strict')
const root=path.join(__dirname,'..')
const {slice}=require(path.join(root,'engine/turbo.cjs'))
const {native}=require(path.join(root,'engine/backend.cjs'))
const {n,m,E,from,until}=require(path.join(root,'lab/hold63.json'))[1]
function exercise(budget){
  native.reset()
  let cursor=from, cuts=0,calls=0
  do{
    const summary={}
    const z=slice(n,m,E,cursor,budget,{local:true,until,summary})
    assert(!z.open&&!z.samples.length&&z.done===!z.cursor)
    if(z.stats.byTail){
      cuts+=z.stats.byTail
      assert.equal(summary.maxFull,m)
      assert.equal(summary.wide,false)
    }
    if(z.cursor)assert.notDeepEqual(cursor,z.cursor)
    cursor=z.cursor
    assert(++calls<2000)
  }while(cursor)
  assert(cuts)
  console.log('Restored 5x12, budget, calls, full-width Tail cuts',budget,calls,cuts)
}
exercise(113)
exercise(65536)
