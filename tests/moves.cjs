'use strict'
const assert=require('node:assert/strict')
const solver=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
assert.equal(solver.backend,'native')
let calls=0,bridges=0,reductions=0,splits=0,flips=0
const sizes=new Set()
function run(n,m,edges,mode){
  native.reset()
  const stack=[[null,null]]
  let work=0,tick=0
  while(stack.length){
    let [cursor,until]=stack.pop()
    do{
      const moving=mode===2?tick%2===0:!!mode
      const budget=mode===2?101+(tick*739)%601:32768
      const out=solver.slice(n,m,edges,cursor,budget,{local:true,basisMoves:moving,
          parallel:mode===2,until,coverage:mode!==2||tick%3!==0,residual:mode!==2||tick%5!==0})
      assert(out.tests<=budget&&!out.open&&!out.samples.length)
      assert.equal(out.done,out.cursor===null)
      const st=out.stats
      if(!moving)assert(!st.basisBridges&&!st.basisReductions)
      if(st.basisBridges||st.basisReductions)sizes.add(n)
      bridges+=st.basisBridges||0
      reductions+=st.basisReductions||0
      if(out.cursor){
        assert.notDeepEqual(cursor,out.cursor)
        if(mode===2){
          flips++
          if(tick<4&&out.cuts.length){
            const cut=out.cuts.at(-1).cursor
            stack.push([cut,until]);until=cut;splits++
          }
          if(tick%7===0)native.reset()
        }
      }
      calls++;tick++;work+=out.tests
      assert(work<1500000&&tick<10000)
      cursor=out.cursor
    }while(cursor)
  }
  return work
}
for(const [n,m] of [[3,14],[4,9],[5,6]]){
  const visits=[0,0,0]
  solver.generate(n,m,edges=>{
    for(const mode of [0,1,2])visits[mode]+=run(n,m,edges,mode)
  })
  if(n===3)assert.equal(visits[0],visits[1])
  console.log(n+'x'+m,'basis off/on/mixed',visits.join('/'))
}
assert(splits&&flips&&bridges&&reductions&&sizes.size>=2)
console.log({calls,bridges,reductions,splits,flips,sizes:[...sizes]})
