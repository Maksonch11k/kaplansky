'use strict'
const path=require('node:path')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const root=path.resolve(__dirname,'..')
const {native}=require('../engine/backend.cjs')
const test=require('../engine/turbo.cjs').slice
const base=(n,m,E,start,count,hooks)=>test(n,m,E,start,count,{...hooks,accelerate:false})
function mark(n,E,path){return {v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,n,E,true,path])).digest('hex')}}
let proof=0,checked=0,invalid=0,resumed=0
assert(native?.walk)
let suite=require(root+'/lab/cases63.json').slice(12,18)
for(const [i,t] of suite.entries())t.kill=[0,1,4,5].includes(i)
for(const {n,E,until,kill} of [...suite,...require('./square64.json')]){
 const testEmpty=cur=>{
   const z=test(n,n,E,cur,1,{until:cur,local:true})
   assert(z.done&&!z.tests&&!z.open&&!z.cursor)
   ++checked
 }
 testEmpty(until)
 for(let j=1;j<until.path.length;j++)testEmpty(mark(n,E,until.path.slice(0,j)))
 const bad=mark(n,E,[...until.path.slice(0,-1),n*n-1])
 assert.throws(()=>test(n,n,E,bad,1,{until:bad,local:true}))
 ++invalid
 if(kill){
   for(const cur of [null,until,mark(n,E,until.path.slice(0,1))]){
     {
       const summary={}
       const z=test(n,n,E,cur,1,{local:true,summary,aliases:true})
       assert(z.done&&z.tests===1&&z.stats.byMap===1&&!z.open&&!z.cursor)
       assert.equal(summary.maxFull,n)
       assert.equal(summary.wide,false)
       ++proof
     }
   }
 }
 const prev=base(n,n,E,null,117,{until,local:true})
 if(!prev.cursor)continue
 let cur=prev.cursor
 for(let j=0;j<7&&cur;j++){
   const z=test(n,n,E,cur,43,{local:true,until})
   assert(z.tests<=43&&!z.open&&z.done===!z.cursor)
   if(z.cursor){
      assert.notDeepEqual(cur,z.cursor)
      assert.equal(base(n,n,E,z.cursor,1,{local:true,until:z.cursor}).tests,0)
   }
   cur=z.cursor;++resumed
 }
}
// Include complete and resumed canonical stars at all three new bounds.
// The old order supplies the cursor. Every digit still needs validation.
let stars=0
for(const [n,m] of [[3,24],[3,40],[4,14],[4,15],[5,12]]){
  const E=Array.from({length:n},(_,i)=>[0,i+1,i,(i+1)%n])
  const prev=base(n,m,E,null,1,{local:true})
  for(const cur of prev.cursor?[null,prev.cursor]:[null]){
    const summary={}
    const z=test(n,m,E,cur,1,{local:true,summary})
    assert(z.done&&z.tests===1&&z.stats.byMap===1&&!z.open&&!z.cursor)
    assert.equal(summary.maxFull,m)
    assert.equal(summary.wide,false)
    if(cur)assert.equal(test(n,m,E,cur,1,{until:cur,local:true}).tests,0)
    stars++
  }
}
// All eligible centres of score 21 and 29 force a simple graph as well.
for (const {n,m,E,from,until} of [require('../lab/live63.json')[4],
 {n:5,m:12,E:[1,2,0,2,3].map((q,i)=>[0,i+1,i,q])},
 {n:5,m:12,E:[1,0,3,4,1].map((q,i)=>[0,i+1,i,q])}]) {
  const prior=base(n,m,E,from||null,1,{local:true,until})
  assert(prior.cursor)
  for(const cursor of [null,from,prior.cursor].filter(z=>z!==undefined)){
    const r=test(n,m,E,cursor,1,{local:true,until})
    assert(r.done&&r.tests===1&&r.stats.byMap===1&&!r.open&&!r.cursor)
    if(cursor) assert.equal(test(n,m,E,cursor,1,{until:cursor,local:true}).tests,0)
    stars++
  }
}
assert(proof>=12&&checked>=10&&invalid>=6&&stars>=5)
let traced=0
for(const n of [8,10,30,64,100])for(const m of [n,n+1,n+2]){
  const E=Array.from({length:n},(_,i)=>[0,i===0?1:i===1?2:i===2?1:i,i,i===0?1:0])
  const z=test(n,m,E,null,1,{local:true})
  const z0=base(n,m,E,null,1,{local:true})
  if(m<=n+1) {
    assert(z.done&&z.tests===1&&z.stats.byMap===1&&!z.open&&!z.cursor)
    if(z0.cursor){
      const t=test(n,m,E,z0.cursor,1,{local:true})
      assert(t.done&&t.tests===1&&t.stats.byMap===1&&!t.open&&!t.cursor)
      assert.equal(test(n,m,E,z0.cursor,1,{until:z0.cursor,local:true}).tests,0)
      ++traced
    }
  }else assert.deepEqual(z.cursor,z0.cursor)
}
assert(traced>0)
console.log({proof,checked,invalid,resumed,stars,traced})
// The first holdout branch was used by tests/banks64.cjs before the
// triangle proof. It must still be addressable by a v4 cursor.
{
  const {n,m,E,from,until}=require('../lab/hold63.json')[0]
  assert(base(n,m,E,from,1,{local:true,until,walk:false}).cursor)
  const summary={}
  const z=test(n,m,E,from,1,{local:true,until,summary})
  assert(z.done&&z.tests===1&&z.stats.byMap===1&&!z.open&&!z.cursor)
  assert.equal(summary.maxFull,m)
  assert.equal(summary.wide,false)
  assert.equal(test(n,m,E,from,1,{local:true,until:from}).tests,0)
  const path=from.path.concat(n*m-1)
  const bad={v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')}
  assert.throws(()=>test(n,m,E,bad,1,{local:true,until:bad}))
}

// Four v4 prefixes contain a square before the unvisited node.
// The square test runs after restoring every digit, even below the cut.
for(const {n,m,E,start,end} of require('../lab/live53.json').filter(t=>t.n===3).slice(6)){
  const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
  const z=test(n,m,E,mark(start),1,{local:true,until:mark(end)})
  assert(z.done&&z.tests===1&&z.stats.byMap===1&&!z.open&&!z.cursor)
  assert.equal(test(n,m,E,mark(start),1,{local:true,until:mark(start)}).tests,0)
  const bad=mark(start.concat(n*m-1))
  assert.throws(()=>test(n,m,E,bad,1,{until:bad,local:true}))
}

// Two midpoints and a third right translation. The m=12 proof uses
// the two different satellite columns. Neither proof covers m=14.
{
  const {n,m,E}=require('../lab/cases63.json')[0]
  const z=test(n,m,E,null,1,{local:true})
  assert(z.done&&z.tests===1&&z.stats.byMap===1&&!z.open&&!z.cursor)
  const ext=test(n,12,E,null,1,{local:true})
  assert(ext.done&&ext.tests===1&&ext.stats.byMap===1&&!ext.open&&!ext.cursor)
  assert(test(n,14,E,null,1,{local:true}).cursor)
}
