'use strict'
// Exercise the original star planner independently of Tree7.
process.env.KAP_TREE7='0'
const assert=require('node:assert/strict')
const {Worker}=require('node:worker_threads')
const {once}=require('node:events')
const {native}=require('../engine/backend.cjs')
const solver=require('../engine/turbo.cjs')
const {stream}=require('../large.cjs')
const {symmetries}=require('../engine/plan.cjs')
const raw=require('../engine/roots.cjs')
const {check}=require('./independent.cjs')
const {E,cursor,choices,front}=require('./front.cjs')
const {analyse}=require('./canonical.cjs')
assert(solver.isoEnabled,'test:iso requires the 6.6 native addon with KAP_ISO66 enabled')

function word(n,m,edges){
  const out=new Int32Array(n)
  assert.equal(native.iso66(Int32Array.of(n,m,3,-1),Int32Array.from(edges.flat()),out),n)
  return [...out].join(',')
}
// Check the exact representative on a full catalogue including all
// noncanonical colourings. The reference exhausts the centraliser of f.
function roots(n,m,total){
  let count=0,distinct=0,retained=0,prev='',perms
  const map=new Map(),output=new Set()
  raw.enumerateRange(n,m,0,total,edges=>{
    const f=edges.map(e=>e[3]),shape=f.join(','),input=edges.map(e=>e[1]).join(',')
    if(prev!==shape){prev=shape;perms=symmetries(f)}
    let best
    for(const perm of perms){
      let t='',k=0
      const names=[]
      for(let i=0;i<n;i++){
        const c=edges[perm[i]][1]
        if(!names[c])names[c]=++k
        t+=names[c]
      }
      if(best===undefined||t<best)best=t
    }
    const id=shape+'|'+best,out=word(n,m,edges)
    if(!map.has(id)){
      map.set(id,out);distinct++
      assert(!output.has(shape+'|'+out))
      output.add(shape+'|'+out)
      const cols=out.split(',').map(Number)
      assert.equal(word(n,m,edges.map(([a,b,p,q])=>[a,cols[p],p,q])),out)
      assert(perms.some(perm=>{
        const labels=[]
        let k=0
        return perm.every((r,i)=>{
          const c=edges[r][1]
          if(!labels[c])labels[c]=++k
          return labels[c]===cols[i]
        })
      }))
    }
    assert.equal(map.get(id),out)
    if(n>8)assert.equal(solver.earlierRoot(n,m,edges),input!==out)
    retained+=+(input===out)
    count++
  })
  assert.equal(count,total)
  if(n<=8){
    assert.equal(distinct,Number(solver.inventory(n,m).chosen))
  }
  assert.equal(retained,distinct)
  console.log({n,m,count,distinct,retained})
}

// The two groups of five leaves can be exchanged with the 2-cycle.
// There are 2*(5!)^2 automorphisms, beyond the fast enumeration budget.
function bigCentraliser(){
  const f=[1,0,0,0,0,0,0,1,1,1,1,1]
  const colours=[1,2,1,3,4,5,6,2,3,4,7,8]
  const all=symmetries(f),words=new Map()
  assert.equal(all.length,28800)
  for(const g of all){
    let k=0
    const names=[]
    const edges=f.map((q,p)=>{
      const c=colours[g[p]]
      if(!names[c])names[c]=++k
      return [0,names[c],p,q]
    })
    words.set(edges.map(e=>e[1]).join(','),edges)
  }
  let kept=0
  for(const [input,edges] of words){
    const canonical=word(12,12,edges)
    assert(words.has(canonical))
    assert.equal(solver.earlierRoot(12,12,edges),input!==canonical)
    kept+=+(input===canonical)
  }
  assert.equal(new Set([...words.values()].map(e=>word(12,12,e))).size,1)
  assert.equal(kept,1)
  console.log({automorphisms:all.length,colourings:words.size,kept})
}

function large(){
  let current
  const seq=stream(40,40)
  for(let i=0;i<50991;i++)current=seq.next().value.edges
  assert.deepEqual(current,E)
  assert(!solver.earlierRoot(40,40,E))
  const before=front(solver,false),after=front(solver,true)
  assert.equal(before.bySibling,1451)
  assert.equal(before.children.length,21)
  assert.equal(after.byIso,11)
  assert.equal(after.children.length,13)
  require('./check40.cjs')(E,before.children,after.children)
  const {cells}=analyse(40,40,E,2,40)
  assert.equal(new Set(choices.map(([j,q])=>cells[j*40+q])).size,17)
  // Replay under an already rejected move. Ends inside the duplicate
  // subtree and immediately after it must both be honoured.
  const at=(...path)=>cursor(40,40,E,path)
  for(const path of [[78],[78,0],[78,0,0]]){
    const x=solver.slice(40,40,E,at(...path),1,{local:true})
    assert.deepEqual(x.cursor,at(79))
    assert.equal(x.stats.byIso,1)
  }
  const interval=solver.slice(40,40,E,at(78,0),3,{local:true,until:at(78,1)})
  assert(interval.done&&!interval.open&&interval.tests===1)
  const empty=solver.slice(40,40,E,at(78,0),2,{local:true,until:at(78,0)})
  assert(empty.done&&empty.tests===0&&!empty.stats.byIso)
  // With the cheap sibling special case disabled the exact orbits stand alone.
  for(const k of [40,78,152,1443,1478]){
    const x=solver.slice(40,40,E,at(k),1,{local:true,siblings:false})
    assert.equal(x.cursor?.path.length===2,after.children.includes(choices[k]))
  }
  const f=solver.slice(40,40,E,null,1,{local:true,fixed:true})
  assert(!f.stats.byIso&&!f.stats.byStart)
  console.log({choices:choices.length,old:before.children.length,current:after.children.length,byIso:after.byIso})
}
async function planner(n,m){
  const worker=new Worker(require.resolve('../worker.cjs'),{workerData:{role:'plan'}})
  try{
    let first=0,after=null,seen=0
    const seq=stream(n,m)
    for(const count of [37,43]){
      const res=once(worker,'message')
      worker.postMessage({n,m,first,count,after})
      const [msg]=await res
      assert.equal(msg.list.length,count)
      for(let i=0;i<count;i++){
        const edges=msg.list[i]
        if(n>12)assert.deepEqual(edges,seq.next().value.edges)
        const skip=msg.earlier[i]
        assert.equal(skip,edges.map(e=>e[1]).join(',')!==word(n,m,edges))
        assert.equal(!!solver.slice(n,m,edges,null,1,{local:true}).stats.byStart,skip)
        seen+=+skip
      }
      after=msg.after;first+=count
    }
    assert(seen>0&&seen<first)
    console.log({n,m,first,seen})
  }finally{await worker.terminate()}
}
async function main(){
  assert.equal(native.iso66(new Int32Array(4),new Int32Array(),new Int32Array()),-1)
  assert.equal(native.iso66(Int32Array.of(9,10,3,-1),Int32Array.of(0,1,1,2),new Int32Array(9)),-1)
  for(const [n,m,d] of [[3,3,4],[3,4,6]])console.log(check(n,m,d))
  for(const [n,m] of [[4,6],[5,6],[6,8]])roots(n,m,Number(raw.inventory(n,m).chosen))
  // The first complete function, including all colourings of that function.
  roots(9,10,10746)
  bigCentraliser()
  large()
  // Separate contexts label graphs on independent threads.
  await Promise.all([[9,10],[13,16],[40,40]].map(([n,m])=>planner(n,m)))
  console.log('Turbo 6.6 ISO OK')
}
main().catch(e=>{console.error(e);process.exitCode=1})
