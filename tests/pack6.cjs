'use strict'
// Full replay on a fresh instance. No external files or running servers.
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const meta=require('../transfer/knowledge.json')
const {sha,system,prove,rule}=require('../transfer/verify.cjs')
const {native}=require('../engine/backend.cjs')
assert(native?.reprove)
const compressed=fs.readFileSync(path.join(__dirname,'../transfer/knowledge.gz'))
assert.equal(compressed.length,meta.bytes)
assert.equal(sha(compressed),meta.sha)
const bytes=require('node:zlib').gunzipSync(compressed)
const hashes=new Set(),refs=[]
const start=performance.now()
let at=0
while(at<bytes.length){
  let end=bytes.indexOf(10,at)
  if(end<0)end=bytes.length
  const [key,reason,origin,us,parents]=JSON.parse(bytes.toString('utf8',at,end))
  const hash=sha(key)
  assert(!hashes.has(hash))
  hashes.add(hash)
  assert(typeof origin==='string'&&origin.length<=64)
  assert(us>=1&&us<=5000)
  if(reason==='pair')assert(rule(JSON.parse(key)))
  else{
    const t=system(key)
    assert(t)
    assert.equal(prove(...t),reason,'unconfirmed '+hash)
  }
  if(parents){
    assert.equal(parents.length,2)
    assert.equal(new Set([hash,...parents]).size,3)
    refs.push(...parents)
  }
  at=end+1
}
assert.equal(hashes.size,meta.total)
assert.equal(refs.length,2*meta.mined)
assert.equal(meta.total,meta.imported+meta.mined)
for(const ref of refs)assert(hashes.has(ref))
for(const [rank,R,reason] of require('../transfer/seed.json').items){
  const key=JSON.stringify([rank,R])
  assert.equal(require('../engine/index.cjs').solveRelations(rank,R),reason)
  hashes.add(sha(key))
}
console.log('Full replay OK',{packed:meta.total,parents:refs.length,includingSeed:hashes.size,
  seconds:(performance.now()-start)/1000})
