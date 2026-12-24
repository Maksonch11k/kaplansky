'use strict'
// Benchmark identical cursor intervals. Prefer the actual 6.5 addon if
// installed next to this release. The fallback runs the old path in 6.6.
const path=require('node:path')
const assert=require('node:assert/strict')
const os=require('node:os')
const {front,E,cursor,choices}=require('./front.cjs')
const current=require('../engine/turbo.cjs')
const addon=require('../engine/backend.cjs').native
assert(current.isoEnabled)
const base=path.resolve(__dirname,'../../../turbo65/Turbo65Lab')
let prior=current,old=addon
if(process.platform==='linux'&&require('node:fs').existsSync(base+'/native/kap.node')){
  prior=require(base+'/engine/turbo.cjs')
  old=require(base+'/engine/backend.cjs').native
  assert(old&&!old.walk66)
}
const versions=[{solver:prior,binary:old,iso:false},{solver:current,binary:addon,iso:true}]
const rows=[]
function measure(name,f,repeats=7){
  const values=[[],[]],counts=[]
  for(let trial=-1;trial<repeats;trial++)for(const i of trial%2?[1,0]:[0,1]){
    const v=versions[i]
    v.binary.reset()
    const t=performance.now(),count=f(v),ms=performance.now()-t
    if(trial===-1)counts[i]=count
    else{assert.deepEqual(count,counts[i]);values[i].push(ms)}
  }
  rows.push({name,repeats,results:counts.map((count,i)=>({
    version:i?'6.6':old===addon?'6.6 iso=false':'6.5',...count,
    medianMs:+values[i].sort((a,b)=>a-b)[Math.floor(repeats/2)].toFixed(2)}))})
}
function intervals(set){
  return ({solver,iso})=>{
    let tests=0,open=0,byIso=0
    for(const {n,m,star,start,until} of set){
      const x=solver.slice(n,m,star,start,65536,{local:true,until,iso})
      assert(x.done&&!x.cursor&&!x.open)
      tests+=x.tests;open+=x.open;byIso+=x.stats.byIso||0
    }
    return {intervals:set.length,tests,byIso,open}
  }
}
function interval(n,m,star,start,limit,boundary){
  const x=prior.slice(n,m,star,start,limit,{local:true,iso:false,until:boundary})
  assert(!x.open)
  return {n,m,star,start,until:x.cursor||boundary||null}
}
const set=front(prior,false).children.map(([j,q])=>{
  const k=choices.findIndex(([a,b])=>a===j&&b===q)
  return interval(40,40,E,cursor(40,40,E,[k]),512,cursor(40,40,E,[k+1]))
})
measure('40x40 #50991, all first-level ordinals individually',({solver,iso})=>{
  const x=front(solver,iso)
  return {tested:choices.length,bySibling:x.bySibling,byIso:x.byIso,descended:x.children.length}
})
measure('40x40 #50991, 512 tests of 6.5 per surviving child',intervals(set))
const sample=require('../lab65/data/stars.json').find(t=>t.n===6&&t.m===12&&t.i===1350)
measure('6x12 lab65 i=1350',intervals([interval(6,12,sample.E,null,8192)]))
const shared=require('../lab/fronts.json').filter(t=>t.shape==='fan'&&t.n<t.m)
  .map(({n,m,E:star,until})=>({n,m,star,start:null,until}))
measure('lab/fronts rectangular fans',intervals(shared))
const starts=[]
require('../engine/roots.cjs').enumerateRange(9,10,0,10746,edges=>{starts.push(edges)})
measure('9x10 first complete function, planner only',({solver})=>{
  let skipped=0
  for(const star of starts)skipped+=+solver.earlierRoot(9,10,star)
  return {raw:starts.length,skipped,retained:starts.length-skipped}
},5)
console.log(JSON.stringify({os:os.platform(),cpu:os.cpus()[0].model,node:process.version,rows},null,2))
