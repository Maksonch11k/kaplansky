'use strict'
const assert = require('node:assert/strict')
const native=require('./native/kap.node')
const {slice}=require('./engine/turbo.cjs')
const t=require('./lab/live63.json')[1]
const a=new Int32Array(6)
assert.equal(native.project65(new Int32Array(5)),-1)
for(const [value,budget] of [['',0],['-1',0],['3x',0],['1000001',0],['1',65536],['2',2],['0',0]]){
 process.env.KAP_PROJECT65=value
 native.reset()
 assert.equal(native.project65(a),budget)
 assert(a.every(x=>x===0))
 require('./transfer/archive.cjs').attach(native)
 const z=slice(t.n,t.m,t.E,t.from,65536,{local:true,until:t.until})
 assert(!z.open)
 assert.equal(native.project65(a),budget)
 assert(a[0]<=budget)
 if(!budget)assert(a.every(x=>x===0))
 else assert(a[0]>0)
 console.log(JSON.stringify({value,budget,stats:[...a]}))
}
