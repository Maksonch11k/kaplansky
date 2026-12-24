'use strict'
// Freeze intervals with the old solver only. Includes every star with
// exactly one double edge forming a three-term progression on the rows.
const base=require('node:path').resolve(process.argv[2])
const {generate,slice}=require(base+'/engine/turbo.cjs')
const {native}=require(base+'/engine/backend.cjs')
const assert=require('node:assert/strict')
const stars=[],counts={}
native.reset()
assert.equal(require(base+'/transfer/archive.cjs').attach(native),383271)
let i=0
generate(5,12,edges=>{
  const E=structuredClone(edges),n=5,m=12
  const by=[...new Set(E.map(e=>e[1]))].map(j=>E.filter(e=>e[1]===j)).sort((a,b)=>b.length-a.length)
  const type=by[0].length>=3?'triple':by[0].length===1?'simple':
    by.some(g=>g.length===2&&new Set(g.flatMap(e=>e.slice(2))).size===4)?'rectangle':
    by[1].length===2?'adjacent':'ap'
  counts[type]=(counts[type]||0)+1
  if(type==='ap'){
    const z=slice(n,m,E,null,4096,{local:true})
    assert(!z.open&&!z.samples.length)
    stars.push({n,m,i,E,from:null,until:z.cursor||null,tests:z.tests})
  }
  i++
})
console.error(counts)
assert.deepEqual(counts,{triple:60,rectangle:86,ap:36,simple:13,adjacent:18})
console.log(JSON.stringify(stars))
