'use strict'
const fs=require('node:fs'),assert=require('node:assert/strict')
const {reject}=require('../engine/group.cjs')
const {coordinates}=require('../engine/coordinates.cjs')
const data=require('../proofs/ml/open66.json')
assert.equal(data.done,true)
assert.equal(data.count,data.starts)
assert.equal(data.open,data.cases.length)
const proofs=[]
for(const {root,F} of data.cases){
 const red=[]
 for(const start of [0,3]){
  const edges=F.filter(e=>e[2]>=start&&e[2]<start+3).map(([i,j,p,q])=>[i,j,p-start,q-start])
  assert.equal(edges.length,9)
  const cells=new Set()
  for(let [i,j,p,q] of edges){
   assert(p>=0&&p<3&&q>=0&&q<3&&i!==j&&p!==q)
   cells.add(i*3+p);cells.add(j*3+q)
  }
  assert.equal(cells.size,18)
  const stats={collision:0,solvable:0,failed:0}
  const rejected=reject(3,6,edges,stats,{})
  assert(rejected)
  red.push({start,edges,rejected,stats,coordinates:coordinates(3,6,edges)})
 }
 proofs.push({root,components:red})
}
for(const {F} of data.cases){
 const {retry}=require('../engine/last.cjs')
 assert(retry(6,6,F,true))
 assert(retry(6,6,F,false))
}
console.log(JSON.stringify(proofs.map(p=>[p.root,p.components.map(c=>[c.rejected,c.stats])])))
