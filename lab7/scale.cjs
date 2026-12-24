'use strict'
// A fixed amount of work. No extrapolation to the size of the full tree.
const assert=require('node:assert/strict')
const t=require('../engine/turbo.cjs')
const n=1000,m=1000,plan=t.inventory(n,m)
assert(plan.tree7)
let root
t.enumerateRange(n,m,0,1,r=>root=r)
const rows=[]
let cursor=null,steps=0
for(let k=0;k<4;k++){
  const start=performance.now()
  const x=t.slice(n,m,root,cursor,4096,{learning:true,resident:true,parallel:true})
  const ms=+(performance.now()-start).toFixed(2)
  assert(x.cursor&&x.tests===4096&&x.stats.resumedStack===+(k>0))
  assert.equal(x.tests,x.stats.profileSteps+x.stats.linkSteps+x.stats.pairTests)
  steps+=x.tests
  rows.push({steps,ms,depth:x.stats.maxDepth,profileSteps:x.stats.profileSteps,
    linkSteps:x.stats.linkSteps,linkMatrices:x.stats.linkMatrices,
    pairTests:x.stats.pairTests,byCycle:x.stats.byCycle,byShiftClass:x.stats.byShiftClass,
    profile:x.treeProfile,cursor:x.cursor.hash})
  cursor=x.cursor
}
const hot=t.slice(n,m,root,cursor,512,{learning:true,resident:true,parallel:true})
const cold=t.slice(n,m,root,structuredClone(cursor),512,{learning:true,parallel:true})
assert.deepEqual(hot.cursor,cold.cursor)
assert.deepEqual(hot.treeProfile,cold.treeProfile)
assert.deepEqual(hot.preview,cold.preview)
assert(hot.stats.resumedStack&&!cold.stats.resumedStack)
console.log(JSON.stringify({platform:process.platform,node:process.version,plan,root,rows,
  resume:{steps:512,matched:true,hash:cold.cursor.hash}},null,2))
