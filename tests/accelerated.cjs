'use strict'
const assert=require('node:assert/strict')
const solver=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const {estimate}=require('../jobs.cjs')
assert.equal(solver.backend,'native')

if(process.env.KAP_ENUMERATE!=='1'){
  for(const [a,b] of [[3,18],[4,13],[5,10],[6,9],[7,8]]){
    assert.match(estimate(a,b).reason,/1\.4/)
    assert.equal(estimate(b,a).total,0)
  }
  for(const [a,b] of [[3,20],[3,36],[4,14],[4,15],[5,12]]){
    assert.match(estimate(a,b).reason,/Вычислительная проверка Turbo 6\.4/)
    assert.equal(estimate(b,a).total,0)
  }
  for(const [a,b] of [[3,38],[4,16],[5,14],[6,10],[7,10],[8,8]])
    assert.equal(estimate(a,b).reason,null)
}
function drive(n,m,E,mode){
  const front=[[null,null]]
  let count=0,stops=0
  while(front.length){
    let [cursor,until]=front.pop()
    do{
      const budget=mode===0?32768:mode===1?((stops*71)%257+1):461
      const z=solver.slice(n,m,E,cursor,budget,{local:true,until,parallel:mode===2})
      assert(z.tests<=budget)
      assert(!z.open&&!z.samples.length)
      assert.equal(z.done,z.cursor===null)
      count+=z.tests
      assert(count<5000000)
      if(z.cursor){
        assert.notDeepEqual(z.cursor,cursor)
        stops++
        if(mode===2&&stops<3&&z.cuts.length){
          const end=z.cuts[z.cuts.length-1].cursor
          front.push([end,until]);until=end
          native.reset()
        }
      }
      cursor=z.cursor
    }while(cursor)
  }
  return count
}
for(const [n,m] of [[3,12],[4,6],[4,7],[4,8],[5,6]]){
  const sums=[]
  for(let mode=0;mode<3;mode++){
    native.reset()
    let roots=0,count=0
    solver.generate(n,m,E=>{roots++;count+=drive(n,m,E,mode)})
    assert.equal(roots,Number(solver.inventory(n,m).chosen))
    assert(count>=roots);sums.push(count)
  }
  console.log(n+'x'+m,'complete, resumed, split',sums.join('/'),'open=0')
}
let paths=0
solver.generate(4,6,E=>{
  const z=solver.slice(4,6,E,null,3,{local:true,parallel:true})
  if(!z.cursor)return
  paths++
  assert.throws(()=>solver.slice(4,6,E,z.cursor,11,{fixed:true}),/cursor/i)
  assert.throws(()=>solver.slice(4,6,E,{...z.cursor,v:3},11),/cursor/i)
  assert.throws(()=>solver.slice(4,6,E,{...z.cursor,hash:'bad'},11),/cursor/i)
  const zero=solver.slice(4,6,E,z.cursor,17,{until:z.cursor})
  assert(zero.done&&zero.tests===0)
  const pause=solver.slice(4,6,E,null,32768,{continue:()=>false})
  assert.equal(pause.tests,1)
  assert(pause.cursor)
  const a=solver.slice(4,6,E,null,200,{fixed:true}),b=solver.slice(4,6,E,null,200,{fixed:true,js:true})
  assert.deepEqual([a.cursor,a.tests,a.open],[b.cursor,b.tests,b.open])
})
assert(paths>0)
for(const [n,m] of [[3,512],[8,512],[13,16],[16,80],[32,128],[33,80],[64,64]]){
  const E=Array.from({length:n},(_,i)=>[0,i%(m-1)+1,i,(i+1)%n])
  native.reset()
  const z=solver.slice(n,m,E,null,3,{local:true,parallel:true})
  assert(z.tests>0&&z.tests<=3)
  if(z.cursor)solver.slice(n,m,E,z.cursor,2,{local:true})
  console.log(n+'x'+m,'bounded smoke test OK')
}
// A separate, explicitly enabled family experiment. Never count this in
// the universal timings. It must not be used on a fixed star or a cursor.
native.reset()
let graphs=0
solver.generate(3,20,E=>{
  const z=solver.slice(3,20,E,null,32768,{cubic:true})
  assert(z.done&&!z.open&&z.stats.byCubic===1)
  graphs+=z.stats.cubicNodes||0
  const fixed=solver.slice(3,20,E,null,1,{fixed:true,cubic:true})
  assert(!fixed.stats.byCubic)
})
assert.equal(graphs,30166)
console.log('Independent optional graph traversal verified')
