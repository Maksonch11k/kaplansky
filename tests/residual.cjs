'use strict'
const assert=require('node:assert/strict')
const {createHash}=require('node:crypto')
const {native}=require('../engine/backend.cjs')
const solver=require('../engine/turbo.cjs')
assert(native)
let total=0,probes=0,forced=0,compared=0,split=0
for(const set of require('../lab/deep.json')){
  if(set.n>8)continue
  for(const [n,m,id,start,end] of set.items){
    solver.enumerateRange(n,m,id,1,E=>{
      const mark=path=>path&&({v:4,path,hash:createHash('sha256')
        .update(JSON.stringify(['turbo4',n,m,E,true,path])).digest('hex')})
      function visit(cursor,until,budget,allow,parallel=false){
        const summary={}
        const out=solver.slice(n,m,E,cursor,budget,{local:true,until,residual:allow,parallel,summary})
        assert.equal(out.done,out.cursor===null)
        assert(out.tests<=budget)
        assert.equal(out.open,0)
        assert.deepEqual(out.samples,[])
        if(!allow)assert(!out.stats.residualChecks&&!out.stats.byResidual)
        if(out.stats.byResidual){
          assert.equal(summary.maxFull,m)
          assert.equal(summary.wide,false)
          assert(out.stats.residualChecks>=out.stats.byResidual)
        }
        total+=out.tests
        probes+=out.stats.residualProbes||0
        forced+=out.stats.byResidual||0
        return out
      }
      for(const allow of [false,true]){
        native.reset()
        let cur=mark(start),stop=mark(end),count=0
        do{
          const z=visit(cur,stop,32768,allow)
          cur=z.cursor;count+=z.tests
          assert(count<500000)
        }while(cur)
      }
      ++compared
      if(n>6||id!==set.items[0][2])return
      // Switch the proof on/off while resuming. Preserve the same interval
      // endpoints in the original geometric tree, including a split below
      // a prefix which may be discharged earlier by one implementation.
      native.reset()
      const upper=mark(end)
      assert.equal(visit(upper,upper,1,true).tests,0)
      const queue=[[mark(start),upper]]
      let steps=0
      while(queue.length){
        let [cur,stop]=queue.pop()
        do{
          const z=visit(cur,stop,steps===0?2:97+(steps*37)%1200,steps%3!==1,true)
          if(z.cursor&&z.cuts.length&&steps<3){
            const cut=z.cuts[z.cuts.length-1].cursor
            queue.push([cut,stop]);stop=cut;split++
          }
          if(steps%23===0)native.reset()
          cur=z.cursor
          assert(++steps<10000)
        }while(cur)
      }
    })
  }
}
assert(compared>10&&forced>0&&probes>0&&split>0)
console.log({compared,forced,probes,split,total})
