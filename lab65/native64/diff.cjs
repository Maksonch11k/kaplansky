'use strict'
// node diff.cjs [nodes per starting point] [random cases]
const assert=require('node:assert/strict')
const addon=require('./kap.node')
const {coordinates,duplicates}=require('../engine/coordinates.cjs')
const group=require('../engine/group.cjs')
const {reject,certificate}=group
const output=new Int32Array(65536)
const reason=x=>x==='failed'?4:x==='solvable'?2:0
function pack(rank,R) {return Int32Array.of(rank,R.length,...R.flatMap(w=>[w.length,...w]))}
function unpack(buf) {
  let pos=2
  return Array.from({length:buf[1]},()=>{
    const n=buf[pos++]
    return Array.from(buf.subarray(pos,pos+=n))
  })
}
function baseline(n,k,E) {
  const {A,B,G,R}=coordinates(n,k,E)
  if(duplicates(A)||duplicates(B))return [1]
  if(G.length<2)return [2]
  if(!R.length)return [0]
  return [3,G.length,R.map(w=>w.map(x=>Math.sign(x)*(G.indexOf(Math.abs(x))+1)))]
}
function check(n,k,E,flat) {
  const ref=baseline(n,k,E)
  const code=addon.classify(n,k,flat,E.length,output)
  const actual=code===3?[code,output[0],unpack(output)]:[code]
  try {
    assert.deepEqual(actual,ref)
    const probe=addon.probe(n,k,flat,E.length,output)
    if(code!==3) {
      assert.equal(probe,code)
      assert.equal(output[0],0)
    }
    if(code===3) {
      const expected=reason(certificate(ref[1],ref[2]))
      const result=addon.certificate(output)
      assert.equal(result,expected)
      assert.equal(probe===3 || probe===expected,true)
      const saved=addon.remember(output,expected)
      const key=pack(ref[1],ref[2])
      assert.equal(saved,key.length>256?3:expected)
      assert.equal(addon.probe(n,k,flat,E.length,output),saved)
      assert.deepEqual(output.slice(0,key.length),key)
      return [code,result]
    }
    return [code,code]
  } catch(e) {console.error({n,k,E,actual,ref}); throw e}
}
let random=12345678
function rand(n) {random=(Math.imul(random,1664525)+1013904223)>>>0;return Math.floor(random*n/2**32)}
function fuzz(times) {
  const counts={}
  for(let i=0;i<times;i++) {
    const n=2+rand(14),k=2+rand(18),E=[]
    for(let j=rand(k+5);j;j--) {
      const u=rand(k),p=rand(n)
      E.push([u,(u+1+rand(k-1))%k,p,(p+1+rand(n-1))%n])
    }
    const [code,result]=check(n,k,E,Int32Array.from(E.flat()))
    const tag=code+'/'+result
    counts[tag]=(counts[tag]||0)+1
    const rank=i%2?2:2+rand(5)
    const R=Array.from({length:1+rand(i%50===0?36:4)},()=>{
      const w=[]
      for(let j=1+rand(16);j;) {
        const x=(1+rand(rank))*(rand(2)?1:-1)
        if(x!==-w.at(-1) && (j!==1 || x!==-w[0])) {w.push(x);--j}
      }
      return w
    })
    const expected=reason(certificate(rank,R))
    assert.equal(addon.certificate(pack(rank,R)),expected,JSON.stringify([rank,R]))
    counts[expected]=(counts[expected]||0)+1
  }
  console.log('random',times,counts)
}
// Observe actual calls to reject() without modifying the solver on disk.
let jobs=[]
group.reject=function(n,k,E,stats,hooks) {
  jobs.push([k,E.slice(),Int32Array.from(E.flat())])
  return reject(n,k,E,stats,hooks)
}
const {enumerateRange,inventory,slice}=require('../engine/index.cjs')
function test(n,m,budget) {
  const count=Number(inventory(n,m).chosen)
  jobs=[]
  for(const first of new Set([0,Math.floor(count/3),Math.floor(2*count/3),Math.max(0,count-64)])) {
    let left=budget
    enumerateRange(n,m,first,count,E=>{
      if(!(left-=slice(n,m,E,null,left).tests))return false
    })
  }
  const counts={}
  for(const [k,E,flat] of jobs) {
    const [code,result]=check(n,k,E,flat)
    const key=code+'/'+result
    counts[key]=(counts[key]||0)+1
  }
  const stats={collision:0,solvable:0,failed:0},hooks={}
  function js(){
    let total=0
    for(const [k,E] of jobs) total+=reject(n,k,E,stats,hooks)
    return total
  }
  function cpp(){
    let total=0
    for(const [k,E,flat] of jobs) {
      const code=addon.classify(n,k,flat,E.length,output)
      total+=+(code===3?addon.certificate(output)>0:code>0)
    }
    return total
  }
  function memo(){
    let total=0
    for(const [k,E,flat] of jobs) {
      let code=addon.probe(n,k,flat,E.length,output)
      if(code===3) {
        code=addon.certificate(output)
        addon.remember(output,code)
      }
      total+=+(code>0)
    }
    return total
  }
  const expected=js()
  assert.equal(addon.reset(),0)
  assert.equal(memo(),expected)
  assert.equal(cpp(),expected)
  const runs={A:[],B:[],C:[]}
  for(const letter of 'ABCCBACABBAC'){
    const start=performance.now()
    const result=({A:js,B:cpp,C:memo}[letter])()
    runs[letter].push(performance.now()-start)
    assert.equal(result,expected)
  }
  const median=a=>{a.sort((x,y)=>x-y);return (a[1]+a[2])/2}
  const A=median(runs.A),B=median(runs.B)
  console.log(n,m,jobs.length,counts,'ms',A.toFixed(2),B.toFixed(2),'speedup',(A/B).toFixed(2),'memo ms',median(runs.C).toFixed(2),'memo speedup',(A/median(runs.C)).toFixed(2))
}
// Deliberately evict a real key with a different key in the same slot.
// The collision must return a miss, never the inserted test answer.
function slot(key) {
  let hash=2166136261
  for(const x of key)hash=Math.imul(hash^x,16777619)
  return (hash^(hash>>>16))&32767
}
const E0=Int32Array.of(0,1,1,0,0,1,2,3)
const lookup=()=>addon.probe(4,3,E0,2,output)
assert.equal(lookup(),3)
assert.equal(addon.remember(output,0),0)
assert.equal(lookup(),0)
const first=slot(pack(output[0],unpack(output)))
let i=0,other
do {
  assert(++i<1e6)
  other=Int32Array.of(1024,1,3,1,1+(i>>10),1+(i&1023))
} while(slot(other)!==first)
assert.equal(addon.remember(other,4),4)
assert.equal(lookup(),3)
assert.equal(addon.remember(output,1),-1)
assert.equal(addon.reset(),0)
assert.equal(addon.classify(4,3,E0,2,new Int32Array(2)),-1)
check(40,42,[[0,1,1,0],[0,1,2,3]],E0)
const empty=new Int32Array(0)
assert.equal(addon.classify(5000,3,empty,0,output),-1)
assert.equal(addon.classify(4,3,empty,1,output),-1)
assert.equal(addon.classify(4,3,new Uint32Array(4),1,output),-1)
assert.equal(addon.classify(4,3,Int32Array.of(0,3,1,2),1,output),-1)
assert.equal(addon.certificate(Int32Array.of(2,1,2,1)),-1)
assert.equal(addon.certificate(Int32Array.of(2,1,2,1,-1)),-1)
assert.equal(addon.certificate(Int32Array.of(2,1,1,-2147483648)),-1)
for(const [n,m] of [[6,8],[6,10],[7,10],[8,10]])test(n,m,Number(process.argv[2]||1000))
fuzz(Number(process.argv[3]||2000))
