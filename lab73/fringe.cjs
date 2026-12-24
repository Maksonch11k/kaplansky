'use strict'
// Use the complete unfinished frontier of the last rotating search.
// No sorting by time and no dropping unfinished intervals.
const assert=require('node:assert/strict')
const points=require('./fringe.json')
const {next}=require('../lab72/cores.cjs')
const dense=require('../engine/dense67.cjs')
const limit=12000
assert.equal(points.length,400)
assert.equal(new Set(points.map(t=>t.root.dense67)).size,400)
function one(root,here,until,blocks73){
 const begin=performance.now()
 const a=dense.slice(root,here,limit,{blocks73,until,deferred:true})
 const {byEquations73:eq,byForest73:forest,byBlocks73:cover,cuts73:cuts,trials73:trials,timeouts73:limited}=a.stats
 assert.equal(a.open,0)
 return {done:a.done,tests:a.tests,ms:+(performance.now()-begin).toFixed(2),...(blocks73?{eq,forest,cover,cuts,trials,limited}:{})}
}
const results=[]
for(const {root,start,tail,here} of points){
 const id=root.dense67+1
 assert.deepEqual(here.path.slice(0,start.path.length),start.path)
 assert.equal(tail,here.path.length>start.path.length)
 const stop=next(root,start)
 const run=m=>one(root,here,stop,m)
 const [old,now]=id%2?[run(0),run(2)]:[run(2),run(0)].reverse()
 results.push({id,tail,old,now})
 if(results.length%20===0)console.error(results.length,results.filter(t=>t.old.done).length,results.filter(t=>t.now.done).length)
}
const sum=(v,k)=>results.reduce((a,t)=>a+Number(t[v][k]),0)
const report={node:process.version,platform:process.platform,limit,all:results.length}
for(const v of ['old','now']){
 report[v]={done:sum(v,'done'),tests:sum(v,'tests'),ms:+sum(v,'ms').toFixed(2),unfinished:results.filter(x=>!x[v].done).map(x=>x.id)}
}
report.now.limited=sum('now','limited')
report.lost=results.filter(t=>t.old.done&&!t.now.done).map(t=>t.id)
console.error(JSON.stringify(report))
console.log(JSON.stringify({report,results},null,2))
