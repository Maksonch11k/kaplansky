'use strict'
// Test the implication index independently of its rotation algorithm.
const assert=require('node:assert/strict')
const {items}=require('./seed.json')
const {createIndex,createLazyIndex}=require('./index.cjs')
const {solveRelations,slice,enumerateRange}=require('../engine/index.cjs')
for(const [d,R,k] of items)assert.equal(solveRelations(d,R),k)
const index=createIndex(items)
const compact=createLazyIndex(items)
for(const [d,R] of items){
  assert.ok(index.lookup(d,R))
  assert.ok(compact.lookup(d,R))
}
assert.equal(createLazyIndex(items,0).size,0)
assert.equal(createLazyIndex(items,7).size,7)
let state=5131013
function random(max) {
  state=(Math.imul(state,1664525)+1013904223)>>>0
  return Math.floor(max*state/4294967296)
}
const inv=w=>w.slice().reverse().map(x=>-x)
const rot=(w,k)=>w.slice(k).concat(w.slice(0,k))
const edit=(w,p)=>w.map(x=>Math.sign(x)*p[Math.abs(x)-1])
function signed(d,a=[]) {
  if(a.length===d)return [a]
  const out=[]
  for(let i=-d;i<=d;i++)if(i&&!a.includes(i)&&!a.includes(-i))out.push(...signed(d,a.concat([i])))
  return out
}
function cyclic(a,b) {
  if(a.length!==b.length)return false
  for(const w of [a,inv(a)]) {
    for(let i=0;i<w.length;i++) if (b.every((x,j)=>x===w[(i+j)%w.length]))return true
  }
  return false
}
let cases=0,negative=0
for(const d of [2,3]) {
  const transforms=signed(d)
  const rows=items.filter(([n,R])=>n===d&&R.length>=2)
  assert.ok(rows.length)
  for(let i=0;i<32;i++) {
    const [rank,R,reason]=rows[random(rows.length)]
    const local=createIndex([[rank,R,reason,'test']])
    const lazy=createLazyIndex([[rank,R,reason,'test']])
    assert.equal(local.lookup(5,R),null)
    assert.equal(local.lookup(d===2?3:2,R),null)
    assert.deepEqual(local.lookupWithSource(rank,R),[reason,'test'])
    function check(Q) {
      // The same map p must serve ALL words, including pairs with mixed signs.
      const matches=transforms.some(p=>R.every(w=>Q.some(b=>cyclic(edit(w,p),b))))
      assert.equal(local.lookup(rank,Q),matches?reason:null)
      assert.equal(lazy.lookup(rank,Q),matches?reason:null)
      cases++
      if(!matches)negative++
    }
    const p=transforms[random(transforms.length)]
    const B=R.map(w=>edit(rot(random(2)?w:inv(w),random(w.length)),p)).reverse()
    check(B)
    check(B.concat([B[0],[1,2,-1,-2]]))
    check(B.slice(1))
    check(B.map(w=>edit(w,transforms[random(transforms.length)])))
    check(B.map(w=>w.slice(1)))
    check(B.map(w=>w.map(x=>random(2)?-x:x)))
  }
}
assert.ok(negative>50)
assert.equal(createIndex(items,0).size,0)
assert.equal(createIndex(items,7).size,7)
assert.equal(index.lookup(2,[[1,-1,65536]]),null)
assert.equal(index.lookup(2,[[]]),null)
assert.equal(index.lookup(2,[[0]]),null)
assert.equal(index.lookup(2,[['1']]),null)
const exact=new Map(items.map(([d,R,k])=>[JSON.stringify([d,R]),k]))
let visits=0,lookups=0,matched=0,extra=0
enumerateRange(8,10,0,8,E=>{
  const plain=slice(8,10,E,null,1000)
  const via=slice(8,10,E,null,1000,{lookup(rank,R) {
    ++lookups
    let r=exact.get(JSON.stringify([rank,R]))
    if(r)++matched
    else if ((r=index.lookup(rank,R))) ++extra
    return r
  }})
  visits+=plain.tests
  assert.deepEqual([plain.done,plain.cursor,plain.open,plain.samples],
                   [via.done,via.cursor,via.open,via.samples])
})
assert.ok(matched>0 && extra>0)
console.log(JSON.stringify({verified:items.length,variants:index.size,cases,negative,
  visits,lookups,matched,extra}))
