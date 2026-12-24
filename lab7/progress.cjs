'use strict'
const assert=require('node:assert/strict')
const h=require('../engine/hierarchy7.cjs')
// Independent worker stacks for resident and replay comparisons.
delete require.cache[require.resolve('../engine/hierarchy7.cjs')]
const replay=require('../engine/hierarchy7.cjs')
const parts=require('../parts.cjs')
const {meter}=require('../engine/progress7.cjs')
const first=(n,m)=>{let root;h.enumerate(n,m,0,1,r=>root=r);return root}

// The interval boundaries are still exact DFS cursors. Walk every decision
// in a small tree including link tokens, concrete pairs and backtracking.
let position=0,cursor=null,section=null,checks=0,linkMoves=0,cellMoves=0
const root=first(4,4)
do{
  const args={parallel:true,previousPath:cursor?.path,section}
  const out=h.slice(4,4,root,cursor,1,{...args,resident:true})
  const cold=replay.slice(4,4,root,cursor,1,args)
  assert.deepEqual(out.cursor,cold.cursor)
  assert.equal(out.pos,cold.pos)
  assert.deepEqual(out.local,cold.local)
  if(out.done)break
  assert(Number.isFinite(out.pos)&&out.pos>=position-1e-14&&out.pos<1)
  if(out.pos>position&&out.stats.linkSteps)linkMoves++
  if(out.pos>position&&out.stats.pairTests)cellMoves++
  position=out.pos;cursor=out.cursor;section=out.local
  checks++
}while(cursor)
assert(linkMoves>0&&cellMoves>0)

// A pair can advance the branch even when every higher digit is zero.
let previous=null,local=null,firstAdvance=false
const start=first(10,10)
for(let i=0;i<18;i++){
  const out=h.slice(10,10,start,previous,256,{parallel:true,previousPath:previous?.path,section:local,resident:true})
  assert(out.cursor&&out.pos>0&&out.pos<1)
  const plain=replay.slice(10,10,start,previous,256,{resident:true})
  assert.deepEqual(plain.cursor,out.cursor)
  // Both workers share the numeric bounds cache in this test process.
  for(const key of ['tests','pairTests','open','profileSteps','linkSteps','byCycle','byTreeGroup','byQuota','byTwin','resumedStack'])
    assert.equal(plain.stats[key],out.stats[key],key)
  assert.deepEqual(plain.preview,out.preview)
  if(out.stats.profileSteps===0&&out.stats.linkSteps===0&&out.local?.prefix>0)firstAdvance=true
  previous=out.cursor;local=out.local
}
assert(firstAdvance)

// A migrated branch can stay queued on a machine with fewer workers.
const old={links71:true,n:10,m:10,tests:1234,tasks:[{index:0,edges:start,cursor:previous}],total:14,done:0,generated:1,reuse:{}}
parts.prepare(old)
const restored=parts.tracks(old)
assert(restored.tracks[0].fraction>0&&restored.tracks[0].section)
assert.equal(old.tests,1234)
assert.equal(old.tasks[0].parts[0].cursor,previous)
const measured=h.slice(10,10,start,previous,1,{parallel:true,positionOnly:true})
assert.equal(measured.tests,0)
assert.deepEqual(measured.cursor,previous)
assert.equal(measured.pos,restored.tracks[0].fraction)
parts.prepare(old)
assert.deepEqual(parts.tracks(old),restored)

// Check bit positions around the sign bit. Rank is row-major within
// the eligible columns. The guard against underflow is also tested.
const axis={available:Uint32Array.from([0x80000000,3]),stride:2}
const m=meter(axis,axis,1)
m.pair(0,0,32,0,33)
const coordinate=m.report([0],0,0,[],[])
assert(Math.abs(coordinate.pos-5/9)<1e-15)
const tiny=m.report(['',0],0,1,[],[{logOffset:-Infinity,logWidth:-500}])
assert(tiny.pos===0&&Math.abs(tiny.logPos-(Math.log10(5/9)-500))<1e-10)

// No cancellation for a very small covered span, even in a split task.
const piece={lo:1e-47,hi:0.25,section:{fraction:.3,prefix:8},key:0}
const r={links71:true,tasks:[{index:0,parts:[piece,{lo:.25,hi:1}]}],total:2,done:0,generated:1,reuse:{}}
parts.makeGroups(r)
let info=parts.tracks(r)
assert.equal(info.fraction,5e-48)
assert.equal(info.tracks[0].fraction,1e-47)
assert.equal(info.tracks[0].section.prefix,8)
piece.lo=0;piece.logPos=-500
info=parts.tracks(r)
assert.equal(info.logFraction,-500-Math.log10(2))
assert.equal(info.tracks[0].logFraction,-500)
piece.lo=.125
r.tasks[0].parts[1].lo=.5
info=parts.tracks(r)
assert.equal(info.fraction,.1875)
assert.equal(info.tracks[0].fraction,.375)
console.log({checks,linkMoves,cellMoves,firstAdvance})
