'use strict'
// Explicitly use the combined dispatcher. The reference samples were
// measured by old.cjs with the same archive, input order and slice budget.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict')
const root=path.resolve(__dirname,'../../..')
const {native}=require(root+'/engine/backend.cjs'),solver=require(root+'/engine/turbo.cjs')
const {attach}=require(root+'/transfer/archive.cjs')
for(const name of (process.argv.length>2?process.argv.slice(2):['all','blind','selected'])){
 const file=path.resolve(!['all','blind'].includes(name)?__dirname:root+'/joint64/tests',name+'.in')
 for(const line of fs.readFileSync(file,'utf8').trim().split('\n')){
  const [n,m,i,d,...edges]=line.split(' ').map(Number)
  let E
  solver.enumerateRange(n,m,i,1,q=>E=q)
  assert(E&&E.length===d)
  assert.deepEqual(E.flat(),edges)
  native.reset();assert.equal(attach(native),383271)
  let cursor=null,start=process.cpuUsage(),cpu,total=0
  let joint=0,nodes=0,probes=0,maxFull=0,wide=true
  do{
   const summary={}
   const r=solver.slice(n,m,E,cursor,16384,{local:true,joint:true,summary})
   assert(!r.open&&!r.samples.length)
   assert.equal(r.done,!r.cursor)
   cursor=r.cursor;total+=r.tests
   joint+=r.stats.byJoint||0;nodes+=r.stats.jointNodes||0;probes+=r.stats.jointProbes||0
   maxFull=Math.max(maxFull,summary.maxFull);wide&&=summary.wide
   const p=process.cpuUsage(start)
   cpu=(p.system+p.user)/1e6
  }while(cursor&&cpu<180)
  assert.equal(cursor,null)
  if(joint)assert(joint===1&&maxFull===m&&!wide&&total===1)
  console.log(JSON.stringify({name,n,m,i,edges,done:!cursor,total,joint,nodes,probes,cpu}))
 }
}
