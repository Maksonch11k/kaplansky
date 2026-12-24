'use strict'
const assert=require('node:assert/strict')
const {search,templates,validate}=require('../cycles/run.cjs')
for(const [m,count] of [[4,1],[6,1],[10,2],[14,3],[20,3],[22,3],[24,4],[28,4],[30,5],[40,5],[42,6]])assert.equal(templates(3,m),count)
for(const [n,m]of [[4,13],[4,16],[3,15],[3,44],[5,12],[7,10]])assert.equal(search(n,m).status,'unknown')
assert.equal(search(3,28,1,1).reason,'limit')
assert.throws(()=>search(3,28,2,1))
for(const [n,m]of [[4,14],[4,15]])assert.equal(search(n,m,1,4).reason,'limit')
for(const m of [14,18,22]){
  let s=search(3,m),r=search(3,m,3)
  for(const key of ['status','templates','closed','open','checks','pairs'])assert.equal(s[key],r[key])
  assert.equal(r.status,'excluded')
  for(const patch of [{status:'unknown'},{open:1},{closed:0},{templates:0},{paused:true},{finished:r.issued+1},{jobs:[]},{workers:0},{checks:0}])
    assert(!validate({...r,...patch},3,m,3))
}
console.log('Full cycle families, split queue, short budgets and failure cases OK')
