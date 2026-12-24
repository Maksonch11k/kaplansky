'use strict'
// A breadth sample in production mode. No pre-filled rows or core witness.
const t=require('../engine/turbo.cjs')
const assert=require('node:assert/strict')
const budget=Number(process.argv[2]||2048)
const rows=[]
const start=performance.now()
t.generate(10,10,e=>{
  const x=t.slice(10,10,e,null,budget,{local:true})
  const {tests,maxDepth,denseTail,denseFive,denseFour,open,denseUnknown}=x.stats
  assert(x.done||tests===budget)
  rows.push({id:e.dense67,key:e.key,done:x.done,tests,maxDepth,denseFour,denseFive,denseTail,open,denseUnknown})
})
const ms=performance.now()-start
const sum=key=>rows.reduce((s,r)=>s+Number(r[key]),0)
console.log(JSON.stringify({version:'6.7',n:10,m:10,budget,ms,starts:rows.length,done:sum('done'),
 tests:sum('tests'),open:sum('open'),tail:sum('denseTail'),four:sum('denseFour'),five:sum('denseFive'),
 unknown:sum('denseUnknown'),maxDepth:Math.max(...rows.map(r=>r.maxDepth)),rows}))
