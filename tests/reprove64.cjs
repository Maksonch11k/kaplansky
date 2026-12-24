'use strict'
const assert=require('node:assert/strict')
const {native,decode}=require('../engine/backend.cjs')
const {digest}=require('../transfer/verify.cjs')
const {valid}=require('../transfer/reduce.cjs')
// Known answers from the original full verifier. Some run-only examples
// require partial scans after the 7680-row quick attempt was exhausted.
const corpus=[
  [4,2,2,10,-2,-2,-1,2,-1,-2,-1,2,1,-2,11,-1,2,1,-2,1,-2,1,1,-2,-1,-1],
  [4,2,2,9,1,-2,1,-2,-1,-1,-1,2,1,13,-1,-1,2,1,-2,-2,-1,-1,2,1,-2,1,2],
  [4,2,2,12,1,1,-2,-2,-2,-1,2,1,-2,-2,1,-2,9,-1,-2,1,2,1,-2,-2,-2,-2],
  [4,2,2,11,-1,2,1,1,1,-2,1,1,-2,1,-2,11,1,2,1,-2,1,1,-2,-2,1,1,1],
  [4,2,2,10,-1,-1,-1,2,2,-1,2,1,1,2,11,-1,-2,1,1,1,1,2,-1,-2,-2,-1],
  [4,2,2,9,-1,-2,-2,-1,-1,-1,-1,-2,-1,6,2,-1,-1,2,1,2],
  [4,2,2,10,-2,-1,-1,-1,-2,1,1,2,1,1,5,-2,-1,2,-1,-2],
  [4,2,2,6,1,-2,-1,-1,2,1,9,-2,-2,-2,-1,-1,-2,-2,-2,-1],
  [4,3,3,6,-3,2,2,1,-3,1,4,-2,-1,-2,1,4,2,2,-1,-1],
  [4,3,3,5,1,1,2,2,1,4,2,1,2,-1,5,3,-1,3,1,1],
  [4,3,3,5,3,1,1,-3,1,5,-1,-1,2,1,2,4,2,1,1,2],
  [2,2,2,10,1,2,-1,-1,-2,-2,1,1,2,2,6,2,-1,-2,-1,-2,-1],
  [2,2,2,10,1,1,2,1,1,1,2,2,1,-2,6,2,1,2,2,-1,-1],
  [2,2,2,10,-1,-1,-1,-1,-2,1,2,2,-1,-1,6,1,2,-1,-1,-2,-2],
  [0,2,2,6,2,2,-1,-1,-1,2,7,-1,2,-1,2,1,1,2],
  [0,2,2,9,-1,-2,-1,-1,2,-1,-1,2,-1,6,1,-2,-2,-1,2,2],
  [0,2,2,7,-2,-2,-1,-1,-2,1,1,8,-1,2,1,-2,-1,-2,1,2],
  [0,3,2,4,2,-1,-1,2,4,-1,-3,1,-3],
  [0,3,2,5,3,1,1,-3,1,4,2,1,1,2],
  [0,3,2,4,-2,1,1,-2,5,-2,-3,2,2,-3],
  [0,3,3,4,1,3,-1,-3,4,-3,-2,-3,2,4,1,-2,-2,1],
  [0,3,3,4,1,3,-1,-3,6,-1,3,-1,3,-1,-1,4,-3,-2,-3,2],
  [0,3,3,4,1,3,-1,-3,6,-1,3,-1,3,-1,-1,4,1,-2,-2,1]
]
for(const [answer,...packed] of corpus){
  const words=Int32Array.from(packed)
  assert.equal(native.reprove(words),answer)
  const key=JSON.stringify([packed[0],decode(words)])
  const reason=answer===2?'solvable':'failed',origin='test'
  const child={key,reason,origin,kind:0,digest:digest(key,reason,origin)}
  assert.equal(!!valid(child),answer>0)
  assert(!valid({...child,digest:'x'}))
}
for(const v of [[2,2,1,1,1,0],[3,1,2,-1,1],[2,2,3],[3,2,1,1,1,4]])assert.equal(native.reprove(Int32Array.from(v)),-1)
console.log('full reproof passed',corpus.length)
