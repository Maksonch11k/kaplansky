'use strict'
// This laboratory exercises the pre-7.1 traversal explicitly.
process.env.KAP_TREE7='0'
// Same number of counted visits per engine, in round-robin slices.
// Each engine receives its own systematic sample of real production starts.
// Throughput only: a visit is not an equal fraction of the full search.
const assert=require('node:assert/strict')
const path=require('node:path')
const {control}=require('./inputs.cjs')
const versions=['../../../turbo66/Turbo66','..'].map(dir=>{
  const root=path.resolve(__dirname,dir)
  const {native}=require(root+'/engine/backend.cjs')
  const t=require(root+'/engine/turbo.cjs')
  assert(native?.walk66&&t.isoEnabled)
  return {version:require(root+'/package.json').version,t,native,roots:[]}
})
const catalogue=[]
assert(!versions[0].t.denseEnabled&&versions[1].t.denseEnabled)
versions[1].t.generate(10,10,e=>{catalogue.push(e)})
for(const [k,s] of control.entries()){
  versions[0].roots.push(s.E)
  versions[1].roots.push(catalogue[Math.floor((k+.5)*catalogue.length/control.length)])
}
const tests=262144,chunk=512,runs=5
function execute({native,t,roots},limit){
  native.reset()
  const queue=roots.map(E=>({E,cursor:null}))
  let checked=0,maxDepth=0,open=0,tail=0,shape=0,unknown=0,packets=0
  const start=performance.now()
  while(checked<limit){
    assert(queue.length)
    const {E,cursor}=queue.shift()
    const budget=Math.min(limit-checked,chunk)
    const x=t.slice(10,10,E,cursor,budget,{local:true})
    if(!x.done)queue.push({E,cursor:x.cursor})
    assert(x.tests>0&&x.tests<=budget&&(x.done||x.tests===budget))
    checked+=x.tests; packets++
    open+=x.open
    maxDepth=Math.max(maxDepth,x.stats.maxDepth)
    tail+=x.stats.denseTail||0
    shape+=(x.stats.denseFive||0)+(x.stats.denseFour||0)
    unknown+=x.stats.denseUnknown||0
  }
  return {ms:+(performance.now()-start).toFixed(3),
          counts:{checked,packets,finished:roots.length-queue.length,maxDepth,open,tail,shape,unknown}}
}
const data=versions.map(v=>({version:v.version,times:[]}))
for(const v of versions)execute(v,8192)
for(let r=0;r<runs;r++){
  for(const i of r%2?[1,0]:[0,1]){
    const {ms,counts}=execute(versions[i],tests)
    if(r)assert.deepEqual(counts,data[i].counts)
    else data[i].counts=counts
    data[i].times.push(ms)
  }
}
for(const v of data){
  v.medianMS=v.times.slice().sort((a,b)=>a-b)[Math.floor(runs/2)]
  v.visitsPerSecond=Math.round(1000*tests/v.medianMS)
}
const paired=data[0].times.map((ms,i)=>+(ms/data[1].times[i]).toFixed(4))
const medianRatio=paired.slice().sort((a,b)=>a-b)[Math.floor(runs/2)]
const report=JSON.stringify({platform:process.platform,node:process.version,
  cpu:require('node:os').cpus()[0].model,starts:control.length,chunk,tests,runs,data,paired,medianRatio},null,2)
if(!process.argv[2])console.log(report)
else{
  const fs=require('node:fs')
  const target=path.resolve(process.argv[2])
  fs.mkdirSync(path.dirname(target),{recursive:true})
  fs.writeFileSync(target,report+'\n')
  console.log('10×10. Стартов каждой версии — '+control.length+'. Узлов за повтор — '+tests+'. Повторов — '+runs+'.')
  for(const v of data)console.log(v.version+'    '+v.medianMS+' мс    '+v.visitsPerSecond+' узлов/с')
  console.log('Медиана отношения скоростей обхода 6.7 к 6.6 в парных повторах — '+medianRatio.toFixed(2))
  console.log('Объём работы в одном узле разный. Время полного перебора остаётся неизвестным.')
  console.log(target)
}
