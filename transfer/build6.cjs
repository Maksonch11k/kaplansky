'use strict'
// Offline distillation. Inputs are proof-only packages from harvest.cjs.
const fs=require('node:fs'),z=require('node:zlib'),assert=require('node:assert/strict')
const {sha,system,prove,rule}=require('./verify.cjs')
const {Generalizer}=require('./generalize.cjs')
const seen=new Set(),miner=new Generalizer(16384),data=[],mined=[]
const budget={left:300000}
function add(key,reason,origin,parents=null){
  if(seen.has(key))return false
  const p=JSON.parse(key),kind=reason==='pair'?1:0
  const before=performance.now()
  if(kind)assert(rule(p))
  else assert(system(key)&&prove(...p)===reason)
  const us=Math.max(1,Math.min(5000,Math.round((performance.now()-before)*1000)))
  seen.add(key)
  data.push(JSON.stringify([key,reason,origin,us,parents]))
  return true
}
for(const f of process.argv.slice(3)){
  let n=0
  const input=z.gunzipSync(fs.readFileSync(f)).toString()
  for(const s of input.split('\n')){
    if(!s)continue
    const [key,reason,origin]=JSON.parse(s)
    if(!add(key,reason,origin))continue
    n++
    const v=miner.add(key,+(reason==='pair'),budget)
    if(v&&!seen.has(v.key))mined.push([v.key,v.reason,origin,v.parents.map(sha)])
  }
  console.log('distinct input',n,'attempts',miner.trials,'proposals',mined.length)
}
const imported=seen.size
for(const x of mined)add(...x)
const packed=z.gzipSync(data.join('\n'),{level:6})
fs.writeFileSync(process.argv[2],packed,{flag:'wx'})
console.log(JSON.stringify({imported,mined:seen.size-imported,attempts:miner.trials,total:seen.size,bytes:packed.length,sha:sha(packed)}))
