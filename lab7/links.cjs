'use strict'
const assert=require('node:assert/strict')
const {tree,assign}=require('../engine/profile7.cjs')
const L=require('../engine/links7.cjs')
const h=require('../engine/hierarchy7.cjs')
// The upper cut from the example. 19 + 12 + 19. Distribute 12 into
// a 2x2 table with margins (7,5) and (8,4) and refine up to each leaf.
function make(){
  const axis=tree(10,10)
  function put(v,e){
    assign(v,e)
    if(v.size<3)return
    if(v.size===10){put(v.left,19);put(v.right,19)}
    if(v.size===5){put(v.left,9);put(v.right,v.lo===0?5:6)}
    if(v.size===3)put(v.left,3)
    v.cross=e-v.left.e-v.right.e
  }
  put(axis.root,50)
  return axis
}
const rows=make(),cols=make(),matrix=L.create(rows,cols)
matrix.start()
for(let i=0;i<2;i++){
  assert(matrix.apply(i,''))
  assert.equal(matrix.after(i,''),-1)
}
const seen=[]
for(let token='';token!==-1;token=matrix.after(2,token)){
  assert(matrix.valid(2,token))
  assert(matrix.apply(2,token))
  for(let k=3;k<matrix.steps.length;k++)assert(matrix.apply(k,''))
  seen.push(L.four(cols))
  for(const a of [rows,cols]){
    L.activate(a)
    for(let i=0;i<10;i++){
      const sum=Array.from({length:10},(_,j)=>L.get(a,i,j)).reduce((x,y)=>x+y)
      assert.equal(sum,10)
      for(let j=0;j<10;j++){
        let q=j
        while(q<10&&L.get(a,i,q)===0)q++
        assert.equal(L.next(a,i,j,{skippedLabels:0}),q)
      }
    }
    for(const v of a.nodes){
      let e=0
      for(let i=v.lo;i<v.hi;i++)for(let j=i+1;j<v.hi;j++)e+=L.get(a,i,j)
      assert.equal(e,v.e)
    }
  }
}
assert.deepEqual(seen.sort((a,b)=>a[0][0]-b[0][0]),
  [3,4,5,6,7].map(x=>[[x,7-x],[8-x,x-3]]))
// Check each split of this profile independently against brute force,
// including the late stages with up to eight neighbours. Here only the
// size-two blocks have equal children. Their reversal is a symmetry.
const more=L.create(make(),make())
more.start()
let vectors=0
for(const [k,{axis,v,neighbours}] of more.steps.entries()){
  const ids=Array.from(neighbours),weights=ids.map(j=>L.get(axis,v.id,j))
  const expected=new Set(),x=[]
  function enumerate(j,sum){
    if(j===ids.length){
      if(sum!==v.left.exit-v.cross)return
      const first=x.findIndex((a,i)=>2*a!==weights[i])
      if(v.size===2&&first>=0&&2*x[first]<weights[first])return
      expected.add(x.join(','))
      return
    }
    for(let a=0;a<=weights[j];a++){
      if(axis.byId[ids[j]].size===1&&(
          (v.left.size===1&&a>=10)||(v.right.size===1&&weights[j]-a>=10)))continue
      x[j]=a
      enumerate(j+1,sum+a)
    }
  }
  enumerate(0,0)
  assert(expected.size)
  for(let t='';t!==-1;t=more.after(k,t)){
    assert(more.valid(k,t)&&more.apply(k,t))
    const left=ids.map(j=>L.get(axis,v.left.id,j))
    assert(expected.delete(left.join(',')))
    ids.forEach((j,i)=>assert.equal(L.get(axis,v.right.id,j)+left[i],weights[i]))
    vectors++
  }
  assert.equal(expected.size,0)
  assert(more.apply(k,''))
}
// Every split of a small tree including non-first allocation tokens
// survives a pure JSON checkpoint, with interval counts adding up.
let root
h.enumerate(4,4,0,1,r=>root=r)
const run=(cursor,budget,until)=>h.slice(4,4,root,cursor,budget,{parallel:true,until})
let cursor=null,checked=0,steps=0
do{
  const x=run(cursor,17)
  steps+=x.tests
  cursor=JSON.parse(JSON.stringify(x.cursor))
  if(cursor&&cursor.path.some(t=>typeof t==='string'&&t.length)){
    checked++
    const prefix=run(null,100000,cursor)
    assert(prefix.done)
    assert.equal(prefix.tests,steps)
  }
}while(cursor)
assert(checked>0)
assert.equal(steps,run(null,100000).tests)
console.log({allocations:seen.length,example:seen[2],vectors,checked,steps})
