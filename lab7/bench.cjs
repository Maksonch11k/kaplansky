'use strict'
// Use the same half-open interval of the original DFS, even after new pruning.
const assert=require('node:assert/strict')
const before=require('../../../turbo67/Turbo67/engine/turbo.cjs')
const current=require('../engine/turbo.cjs')
const anchors=require('./anchors.cjs')
const width=Number(process.argv[2]||32768), repeats=Number(process.argv[3]||5)
const engine=[before,current],median=a=>a.slice().sort((x,y)=>x-y)[Math.floor(a.length/2)]
const out={node:process.version,platform:process.platform,width,repeats,results:[]}
for(const {id,root,start} of anchors){
  const first=before.slice(10,10,root,start,width,{local:true})
  const until=first.cursor
  assert(until&&first.tests===width)
  const ref=current.slice(10,10,root,start,width,{local:true,propagate:false})
  assert.deepEqual(ref.cursor,until)
  const runs=[[],[]],totals=[]
  for(let i=-1;i<repeats;i++)for(const k of i%2?[1,0]:[0,1]){
    const t=performance.now()
    const result=engine[k].slice(10,10,root,start,500000,{until,local:true})
    const ms=performance.now()-t
    assert(result.done&&result.open===first.open)
    assert.deepEqual(result.samples,first.samples)
    if(i>=0)runs[k].push(+ms.toFixed(3))
    if(totals[k])assert.equal(totals[k].tests,result.tests)
    totals[k]=result.stats
  }
  const ms=runs.map(median)
  out.results.push({id,key:root.key,start,until,totals,runs,ms,speedup:ms[0]/ms[1]})
}
console.log(JSON.stringify(out,null,2))
