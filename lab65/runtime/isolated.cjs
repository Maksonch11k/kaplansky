'use strict'
const assert=require('node:assert/strict')
const copy=process.argv[2]||'vA'
assert(['vA','joint'].includes(copy))
const {slice}=require('./'+copy+'/engine/turbo.cjs')
const j=Number(process.argv[3]||240)
const {n,m,E,i}=require('./inputs/stars.json')[j]
assert(j===240&&i===426&&n===6&&m===12||j===247&&i===47935&&n===8&&m===8)
const elapsed=()=>performance.now()-t
const cpu=()=>{const {user,system}=process.threadCpuUsage(c);return (user+system)/1000}
const t=performance.now(),c=process.threadCpuUsage()
let at10=null,polls=0
const result=slice(n,m,E,null,65536,{joint:true,local:true,parallel:true,jointContinue:()=>{
 polls++
 if(elapsed()>=10000&&at10===null)at10=cpu()
 return elapsed()<60000
},continue:()=>elapsed()<240})
console.log(JSON.stringify({copy,j,n,m,i,cpu:cpu(),wall:elapsed(),at10,polls,done:result.done,tests:result.tests,stats:result.stats}))
