'use strict'
// This laboratory exercises the pre-7.1 traversal explicitly.
process.env.KAP_TREE7='0'
// 1. Same exact prefixes, unrestricted to all 50 pairs, fixed=true.
// 2. A separate control of 128 known native v4 intervals.
// 3. Throughput on default roots (different domains per root).
const {control}=require('./inputs.cjs')
const seeds=require('./prefixes.json')
const path=require('node:path')
const fs=require('node:fs')
const assert=require('node:assert/strict')
const engines=['../../../turbo66/Turbo66','..'].map(dir=>{
  const root=path.resolve(__dirname,dir)
  const engine=require(root+'/engine/turbo.cjs')
  const binary=require(root+'/engine/backend.cjs').native
  assert(engine.isoEnabled && binary)
  return {version:require(root+'/package.json').version,engine,binary}
})
assert(engines[1].engine.denseEnabled&&!engines[0].engine.denseEnabled)
const limit=4096, repeat=3
function median(arr){return arr.slice().sort((a,b)=>a-b)[Math.floor(arr.length/2)]}
function sum(list,key){return list.reduce((s,x)=>s+x[key],0)}
function round(n){return +n.toFixed(3)}
function measure(job,n,warm){
  const times=[[],[]],results=[]
  for(let r=warm?-1:0;r<n;r++){
    for(let i of r%2?[1,0]:[0,1]){
      const {engine,binary}=engines[i]
      binary.reset()
      const start=performance.now(),x=job(engine,i),elapsed=performance.now()-start
      if(results[i]===undefined)results[i]=x
      else assert.deepEqual(results[i],x)
      if(r>=0)times[i].push(round(elapsed))
    }
  }
  return results.map((r,i)=>({version:engines[i].version,...r,ms:median(times[i]),times:times[i]}))
}
function runSet(){
  const all=seeds.map(({origin,id,E})=>({origin,id,depth:E.length,versions:[{},{}]}))
  for(let r=0;r<repeat;r++){
    for(const {binary} of engines)binary.reset()
    for(const [j,{E}] of seeds.entries())for(const i of ((j+r)%2)?[1,0]:[0,1]){
      const before=performance.now()
      const x=engines[i].engine.slice(10,10,E,null,limit,{local:true,fixed:true})
      const us=Math.round(1000*(performance.now()-before))
      assert(x.done||x.tests===limit)
      const stats={tests:x.tests,open:x.open,done:x.done,depth:x.stats.maxDepth,
                   overflow:x.stats.denseUnknown||0}
      const record=all[j].versions[i]
      if(!r){record.stats=stats;record.us=[]}
      else assert.deepEqual(record.stats,stats)
      record.us.push(us)
    }
    console.error('paired run',r+1,'of',repeat)
  }
  function summarize(selected){
    const paired=selected.filter(x=>x.versions.every(y=>y.stats.done))
    for(const x of paired)assert.equal(x.versions[0].stats.open,x.versions[1].stats.open)
    function score(list,i){
      const samples=list.map(x=>x.versions[i])
      const stats=samples.map(x=>x.stats)
      const times=Array.from({length:repeat},(_,r)=>round(samples.reduce((s,x)=>s+x.us[r],0)/1000))
      return {version:engines[i].version,tests:sum(stats,'tests'),finished:sum(stats,'done'),
          open:sum(stats,'open'),overflow:sum(stats,'overflow'),ms:median(times),times}
    }
    return {jobs:selected.length,both:paired.length,
      all:engines.map((_,i)=>score(selected,i)),common:engines.map((_,i)=>score(paired,i))}
  }
  return {limit,repeat,summary:summarize(all),bySource:['6.6','6.7'].map(origin=>({
     origin,...summarize(all.filter(x=>x.origin===origin))})),data:all}
}
function main(){
  const roots=[]
  engines[1].engine.generate(10,10,e=>{roots.push(e)})
  const commonControl=measure((t,i)=>{
    const rows=control.map(s=>t.slice(10,10,s.E,null,500000,{local:true,until:s.until}))
    assert(rows.every(x=>x.done&&!x.cursor&&!x.open))
    return {intervals:rows.length,tests:sum(rows,'tests'),open:sum(rows,'open')}
  },3,true)
  const production=measure((t,i)=>{
    const rows=control.map((s,k)=>t.slice(10,10,i?roots[Math.floor((k+.5)*roots.length/control.length)]:s.E,
        null,2048,{local:true}))
    return {starts:rows.length,tests:sum(rows,'tests'),finished:sum(rows,'done'),open:sum(rows,'open'),
      maxDepth:Math.max(...rows.map(x=>x.stats.maxDepth)),tail:rows.reduce((s,x)=>s+(x.stats.denseTail||0),0)}
  },3,true)
  const result={platform:process.platform,node:process.version,cpu:require('node:os').cpus()[0].model,
     commonControl,production,continuations:runSet()}
  const output=JSON.stringify(result,null,2)+'\n'
  if(process.argv[2])fs.writeFileSync(process.argv[2],output)
  delete result.continuations.data
  console.log(JSON.stringify(result,null,2))
}
main()
