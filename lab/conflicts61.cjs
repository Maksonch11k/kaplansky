const {native}=require('../engine/backend.cjs')
const {slice}=require('../engine/turbo.cjs')
const {minimizePairs}=require('../transfer/reduce.cjs')
const {rule}=require('../transfer/verify.cjs')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const t=require('../lab/live55.json')[4],{n,m,E}=t
const mark=path=>({v:4,path,hash:createHash('sha256').update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
for(const b of [0,1]){
native.reset()
let conflicts=0,proven=0,removed=0,seen=new Set()
native.refine(Int32Array.of(b),6,new Int32Array())
const z=slice(n,m,E,mark(t.start),65536,{until:mark(t.end),local:true,onRule(){},onConflict:a=>{conflicts++;seen.add(JSON.stringify(a))}})
assert(z.done&&!z.open)
for(const key of seen){
 const a=JSON.parse(key),r=minimizePairs(a)
 if(!r)continue
 assert(rule(r));proven++;removed+=(a.length-r.length)/4
}
console.log({n,m,background:b,done:z.done,tests:z.tests,legacy:z.stats.learnedRules,conflicts,unique:seen.size,proven,removed})
}

