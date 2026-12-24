'use strict'
const assert=require('node:assert/strict')
const solver=require('../engine/turbo.cjs')
const {native}=require('../engine/backend.cjs')
const {capacity,pressure}=require('../resources.cjs')
const {retry}=require('../engine/last.cjs')
const fs=require('node:fs'),path=require('node:path')
assert.equal(capacity(10,640,true),0)
assert.equal(capacity(16,1900,true),5)
assert.equal(capacity(2,5000,false),2)
assert.equal(capacity(16,480,false),0)
assert.equal(capacity(8,703,false),0)
assert.equal(capacity(8,704,false),1)
assert.equal(capacity(8,1088,false),2)
assert.equal(capacity(8,960,true),1)
assert.equal(capacity(8,1088,false,768),1)
assert.equal(capacity(8,640,false,0),0)
assert.equal(capacity(8,640,false,320),1)
assert.equal(pressure(255,false),'pause')
assert.equal(pressure(256,false),'reduce')
assert.equal(pressure(384,false),'ok')
assert.equal(pressure(383,true),'pause')
assert.equal(pressure(384,true),'reduce')
assert.equal(pressure(640,true),'ok')
const snippets=require('../proofs/ml/open66.json').cases
for(const {F} of snippets){
  const x=retry(6,6,F,true)
  assert(x);assert.deepEqual(retry(6,6,F,false),x)
}
const tags=new Set()
for(const name of ['verification','short']){
  const rows=fs.readFileSync(path.join(__dirname,'..','proofs/group',name+'.jsonl'),'utf8').trim().split('\n').map(JSON.parse)
  for(const x of rows){
    assert.equal(x.done,true);assert.equal(x.open,0);assert(x.port<=x.plans)
    const key=x.L+'/'+x.m
    assert(!tags.has(key));tags.add(key)
  }
}
assert.equal(tags.size,38)
for(let w=4;w<=8;w++)for(let k=1;2*k<w;k++){
 const key=w===4?3:w===5&&k===1?4:10*(w-k)+k
 for(let m=8;m<=(w===4?15:10);m++)assert(tags.has(key+'/'+m))
}
// Check 3 execution paths through the same interval. Force suspensions
// on non-branching and rejected siblings as well as deeper DFS frames.
let checked=0
for(const [n,m] of [[3,14],[4,10],[5,6],[6,6],[6,10],[7,10],[8,10]]){
 const total=Number(solver.inventory(n,m).chosen)
 let count=0
 for(let k=0;k<Math.min(16,total);k++){
  const index=Math.floor(k*total/Math.min(total,16))
  solver.enumerateRange(n,m,index,1,E=>{
    const ref=solver.slice(n,m,E,null,223,{js:true})
    for(const batch of [false,true]){
      native?.reset()
      let cursor=null,tests=0,open=0
      do{
        const budget=Math.min(223-tests,tests<5?1:19)
        const result=solver.slice(n,m,E,cursor,budget,{batch,aliases:false})
        tests+=result.tests;open+=result.open
        assert.equal(result.done,result.cursor===null)
        cursor=result.cursor
      }while(cursor&&tests<223)
      assert.equal(tests,ref.tests)
      assert.equal(open,ref.open)
      assert.deepEqual(cursor,ref.cursor)
    }
    count+=ref.tests
  })
 }
 console.log(n+'x'+m,'visited',count)
 checked+=count
}
if(native){
 const out=new Int32Array(20),line=Int32Array.of(4,4,1,1,0,0,1,5,0)
 assert.equal(native.siblings(line,line),0)
 assert.equal(native.siblings(out,new Int32Array(0)),0)
 assert.equal(native.siblings(out,Int32Array.of(4,4,1,8,0,0,1,5,0)),0)
 assert.equal(native.bouquet(4,Int32Array.of(1,4,0,1,2,-1)),-1)
 assert.equal(native.figure(4,Int32Array.of(0,1),Int32Array.of(1)),-1)
}
console.log('Cursor replay, memory budgets, block manifests and retries passed',checked)
