'use strict'
// Use the same *end cursor* even if the new search skips thousands of
// visits. Include the price of constructing tables on a cold engine.
const assert=require('node:assert/strict')
const points=require('./fringe.json')
const {next}=require('../lab72/cores.cjs')
const dense=require('../engine/dense67.cjs')
const {results,report}=require('./result-hard.json')
const startRun=performance.now()
function one(id,ref,blocks73){
 const {root,here,start}=points.find(p=>p.root.dense67===id-1)
 const until=ref.path?mark(root,here,ref.path):next(root,start)
 const begin=performance.now()
 const x=dense.slice(root,here,ref.tests+1,{blocks73,until,deferred:true})
 const ms=+(performance.now()-begin).toFixed(2)
 assert(x.done&&!x.open)
 if(!blocks73)assert.equal(x.tests,ref.tests)
 return {tests:x.tests,ms,trials:x.stats.trials73,filtered:x.stats.bySupport,covers:x.stats.byBlocks73,limited:x.stats.timeouts73}
}
function mark(root,here,path){
 const {createHash}=require('node:crypto')
 const seed=[]
 let i=0
 for(const x of root.key.split('-')[1]){
   for(let j=1;j<Number(x);j++)seed.push([0,1,i+j-1,i+j])
   i+=Number(x)
 }
 const digest='055f73399dda13a2e45044a1868e17a00eac83e2a50f853c3d233fcc7a0a34ee'
 const hash=createHash('sha256').update(JSON.stringify(['dense'+here.v,digest,0,root.key,seed,path])).digest('hex')
 return {v:here.v,path,hash}
}
const rows=[]
for(const {id,old} of results){
 const run=m=>one(id,old,m)
 const [base,current]=rows.length%2?[run(0),run(2)]:[run(2),run(0)].reverse()
 rows.push({id,base,current})
 console.error(id,base.ms,current.ms,base.tests,current.tests)
}
const sum=(v,k)=>+rows.reduce((s,x)=>s+x[v][k],0).toFixed(2)
console.log(JSON.stringify({report:{all:report.all,version:require('../package.json').version,node:process.version,
  base:{ms:sum('base','ms'),tests:sum('base','tests')},current:{ms:sum('current','ms'),tests:sum('current','tests')},
  faster:rows.filter(x=>x.base.ms>x.current.ms).map(x=>x.id),elapsedMs:+(performance.now()-startRun).toFixed(2)},rows},null,2))

