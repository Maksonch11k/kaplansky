'use strict'
const assert=require('node:assert/strict')
const solver=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
assert.equal(solver.backend,'native')
let calls=0,proven=0,covered=0,checks=0,splits=0,flips=0
const rows=new Set()
function run(n,m,edges,mode){
  native.reset()
  const queue=[[null,null]]
  let count=0,steps=0
  while(queue.length){
    let [cursor,until]=queue.pop()
    do{
      const opt=mode===2?steps%3!==1:mode===1
      const summary={},residual=steps%2===0
      const budget=mode===2?(steps*71)%697+7:32768
      const o=solver.slice(n,m,edges,cursor,budget,{local:true,until,parallel:mode===2,
                       coverage:opt,residual,summary})
      assert(o.tests<=budget&&!o.open&&!o.samples.length)
      assert.equal(o.done,o.cursor===null)
      if(!opt)assert(!(o.stats.byCoverage||o.stats.coverageChecks||o.stats.relationProofs))
      if(!residual)assert(!o.stats.byResidual)
      if(o.stats.byCoverage){
        assert(summary.maxFull===m&&!summary.wide)
        assert(o.stats.byCoverage<=o.stats.coverageChecks)
        rows.add(n)
      }
      checks+=o.stats.coverageChecks||0;covered+=o.stats.byCoverage||0
      proven+=o.stats.relationProofs||0
      ++calls;count+=o.tests;steps++
      if(o.cursor){
        assert.notDeepEqual(cursor,o.cursor)
        if(mode===2){
          flips+=+(opt!==(steps%3!==1))
          if(steps<=3&&o.cuts.length){
            const cut=o.cuts[o.cuts.length-1].cursor
            queue.push([cut,until]);until=cut;++splits
          }
          if(steps%23===0)native.reset()
        }
      }
      cursor=o.cursor
      assert(steps<5000&&count<1000000)
    }while(cursor)
  }
  return count
}
for(const [n,m] of [[3,14],[4,8],[5,6]]){
  const visits=[0,0,0]
  solver.generate(n,m,edges=>{
    for(const mode of [0,1,2])visits[mode]+=run(n,m,edges,mode)
    const a=solver.slice(n,m,edges,null,41,{aliases:false,coverage:true})
    const b=solver.slice(n,m,edges,null,41,{aliases:false,coverage:false})
    assert.deepEqual([a.cursor,a.tests,a.open],[b.cursor,b.tests,b.open])
    assert(!a.stats.byCoverage&&!b.stats.byCoverage)
  })
  console.log(n+'x'+m,'off/on/switched',visits.join('/'))
}
assert(splits&&flips&&checks&&covered&&proven&&rows.size>=3)
console.log({calls,checks,covered,proven,splits,flips,rows:[...rows]})
